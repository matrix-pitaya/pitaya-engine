@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "PITAYA_SETUP=%~f0"
set "PITAYA_ACTION=%~1"
set "PITAYA_VERSION=%~2"
set "PITAYA_EXTRA=%~3"
powershell.exe -NoLogo -NoProfile -NonInteractive -Command "$s = [IO.File]::ReadAllText($env:PITAYA_SETUP); & ([scriptblock]::Create($s.Substring($s.LastIndexOf('# PowerShell entry'))))"
exit /b %errorlevel%

# PowerShell entry
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Add-Type -AssemblyName System.IO.Compression.FileSystem

$root = Split-Path -Parent $env:PITAYA_SETUP
$repository = 'matrix-pitaya/pitaya-engine'
$manifest = Join-Path $root 'Dependencies.json'
$cache = Join-Path $root 'intermediate\Setup'
$output = Join-Path $root 'exe\x64\Release'
$folders = [ordered]@{
    ThirdParty = Join-Path $root 'thirdparty'
    Mono       = Join-Path $output 'mono'
}
$runtimeDlls = @(
    'GLEW\dll\glew32.dll'
    'GLFW\dll\glfw3.dll'
    'mimalloc\dll\mimalloc.dll'
    'mimalloc\dll\mimalloc-redirect.dll'
)
$versionPattern = '^[0-9]+\.[0-9]+\.[0-9]+$'

function Get-FileDigest($path) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        $file = [IO.File]::OpenRead($path)
        try { return [BitConverter]::ToString($sha.ComputeHash($file)).Replace('-', '').ToLowerInvariant() }
        finally { $file.Dispose() }
    }
    finally { $sha.Dispose() }
}

# Hash the relative names and contents in a fixed order. Timestamps are irrelevant.
function Get-TreeDigest($directory) {
    if (![IO.Directory]::Exists($directory)) { return '' }
    $paths = [IO.Directory]::GetFiles($directory, '*', [IO.SearchOption]::AllDirectories)
    [Array]::Sort($paths, [StringComparer]::Ordinal)
    $data = [Text.StringBuilder]::new()
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        foreach ($path in $paths) {
            $file = [IO.File]::OpenRead($path)
            try { $digest = $sha.ComputeHash($file) }
            finally { $file.Dispose() }
            $relative = $path.Substring($directory.Length + 1).Replace('\', '/')
            [void]$data.Append([Convert]::ToBase64String($digest)).Append(' ').Append($relative).Append([char]10)
        }
        $hash = $sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($data.ToString()))
        return [BitConverter]::ToString($hash).Replace('-', '').ToLowerInvariant()
    }
    finally { $sha.Dispose() }
}

function Assert-Package($name, $directory) {
    if ($name -eq 'ThirdParty') {
        $required = $runtimeDlls + @(
            'ASSIMP\lib\assimp-vc143-mt.lib', 'bullet\lib\BulletDynamics.lib',
            'eastl\lib\EASTL.lib', 'eastl\include\EASTL\vector.h', 'entt\entt\entt.hpp',
            'GLEW\lib\glew32.lib', 'GLFW\lib\glfw3dll.lib', 'glm\glm.hpp',
            'mimalloc\lib\mimalloc.dll.lib', 'Mono\include\mono-2.0\mono\jit\jit.h',
            'Mono\lib\mono-2.0-sgen.lib', 'yaml\lib\yaml-cpp.lib'
        )
    }
    else {
        $required = @(
            'bin\mono.exe', 'bin\mono-2.0-sgen.dll', 'etc\mono\config',
            'lib\mono\4.5\mscorlib.dll', 'lib\mono\4.5\csc.exe',
            'lib\mono\4.5\Microsoft.CodeAnalysis.dll', 'lib\mono\4.5\Microsoft.CodeAnalysis.CSharp.dll',
            'lib\mono\4.5\System.Collections.Immutable.dll', 'lib\mono\4.5\Facades\netstandard.dll'
        )
        if (!(Test-Path -Path (Join-Path $directory 'lib\mono\gac\Mono.Cecil\0.11.*\Mono.Cecil.dll') -PathType Leaf)) {
            throw "Missing Mono.Cecil 0.11 in $directory"
        }
    }
    foreach ($file in $required) {
        if (![IO.File]::Exists((Join-Path $directory $file))) { throw "Missing $name file: $file" }
    }
}

function Install-PackageFiles($name, $package, $verify) {
    $directory = $folders[$name]
    $version = $package.Version
    if ($version -notmatch $versionPattern -or $package.SHA256 -notmatch '^[a-f0-9]{64}$' -or
        $package.ContentSHA256 -notmatch '^[a-f0-9]{64}$') {
        throw "Invalid $name entry in Dependencies.json."
    }
    Write-Host "Checking $name v$version..."
    if ((Get-TreeDigest $directory) -eq $package.ContentSHA256) { return }
    if ($verify) { throw "$name is missing or modified. Run Setup.bat to restore it." }

    $asset = "Pitaya-$name-v$version.zip"
    $zip = Join-Path $cache $asset
    [void][IO.Directory]::CreateDirectory($cache)
    if (![IO.File]::Exists($zip) -or (Get-FileDigest $zip) -ne $package.SHA256) {
        $url = "https://github.com/$repository/releases/download/deps-v$version/$asset"
        Write-Host "Downloading $asset..."
        # Keep partial downloads so a retry can resume a large archive.
        & curl.exe --fail --location --proto '=https' --retry 3 --connect-timeout 30 --continue-at - --output "$zip.part" $url
        if ($LASTEXITCODE -ne 0) { throw "Download failed for $asset. Run Setup.bat again to retry." }
        if ((Get-FileDigest "$zip.part") -ne $package.SHA256) {
            Remove-Item -LiteralPath "$zip.part"
            throw "SHA256 mismatch for $asset."
        }
        Move-Item -LiteralPath "$zip.part" -Destination $zip -Force
    }

    # Validate the extracted tree before replacing any existing installation.
    $stage = Join-Path $cache ("stage-" + [IO.Path]::GetRandomFileName())
    [IO.Compression.ZipFile]::ExtractToDirectory($zip, $stage)
    Assert-Package $name $stage
    if ((Get-TreeDigest $stage) -ne $package.ContentSHA256) { throw "Invalid contents in $asset." }
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($directory))
    $backup = $null
    if ([IO.Directory]::Exists($directory)) {
        $backup = Join-Path $cache ("backup-$name-" + [IO.Path]::GetRandomFileName())
        [IO.Directory]::Move($directory, $backup)
        Write-Host "Saved the previous $name directory at $backup"
    }
    try { [IO.Directory]::Move($stage, $directory) }
    catch {
        if ($backup) { [IO.Directory]::Move($backup, $directory) }
        throw
    }
}

function Sync-RuntimeDlls($verify) {
    $sources = foreach ($relative in $runtimeDlls) { Join-Path $folders.ThirdParty $relative }
    $sources += [IO.Directory]::GetFiles((Join-Path $folders.Mono 'bin'), '*.dll')
    foreach ($source in $sources) {
        $target = Join-Path $output ([IO.Path]::GetFileName($source))
        if ([IO.File]::Exists($target) -and (Get-FileDigest $source) -eq (Get-FileDigest $target)) { continue }
        if ($verify) { throw "Missing or outdated DLL: $target" }
        Copy-Item -LiteralPath $source -Destination $target -Force
        Write-Host "Installed $target"
    }
}

function New-PackageArchive($name, $version, $contentHash) {
    $directory = $folders[$name]
    Assert-Package $name $directory
    if (Get-ChildItem -LiteralPath $directory -Recurse -Force -Attributes ReparsePoint | Select-Object -First 1) {
        throw "Remove links from $name before publishing."
    }
    [void][IO.Directory]::CreateDirectory($cache)
    $zip = Join-Path $cache "Pitaya-$name-v$version.zip"
    Write-Host "Packing $zip..."
    $temp = "$zip.part"
    if ([IO.File]::Exists($temp)) { Remove-Item -LiteralPath $temp }
    [IO.Compression.ZipFile]::CreateFromDirectory($directory, $temp, [IO.Compression.CompressionLevel]::Optimal, $false)
    if ((Get-TreeDigest $directory) -ne $contentHash) { throw "$name changed while being packaged." }
    Move-Item -LiteralPath $temp -Destination $zip -Force
    return [pscustomobject][ordered]@{
        Version       = $version
        SHA256        = Get-FileDigest $zip
        ContentSHA256 = $contentHash
    }
}

function Invoke-GitHub {
    & gh @args
    if ($LASTEXITCODE -ne 0) { throw 'GitHub CLI failed. Fix the issue and retry with the same version.' }
}

function Get-PackageRelease($tag) {
    $json = Invoke-GitHub api "repos/$repository/releases?per_page=100" | Out-String
    $releases = ConvertFrom-Json -InputObject $json
    return $releases | Where-Object { $_.tag_name -eq $tag }
}

function Publish-Packages($packages, $version) {
    $changes = @()
    foreach ($name in $folders.Keys) {
        $hash = Get-TreeDigest $folders[$name]
        if ($hash -eq $packages.$name.ContentSHA256) { continue }
        if ([version]$version -le [version]$packages.$name.Version) {
            throw "Choose a version newer than $($packages.$name.Version) for $name."
        }
        $packages.$name = New-PackageArchive $name $version $hash
        $changes += $name
    }
    if (!$changes.Count) {
        Write-Host 'Dependencies are unchanged. Nothing to publish.'
        return
    }

    # A retry can resume our draft without replacing any uploaded assets.
    $tag = "deps-v$version"
    $title = "Pitaya dependencies v$version"
    $release = Get-PackageRelease $tag
    if (!$release) {
        $notes = "Updated packages for Windows x64 - $($changes -join ', '). Run Setup.bat to install the versions pinned in Dependencies.json."
        Invoke-GitHub release create $tag --repo $repository --draft --title $title --notes $notes
    }
    elseif ($release.name -ne $title) { throw "Release $tag already exists. Choose another version." }

    foreach ($name in $changes) {
        $asset = "Pitaya-$name-v$version.zip"
        $existing = if ($release) { $release.assets | Where-Object { $_.name -eq $asset } }
        if ($existing -and $existing.state -eq 'uploaded') { continue }
        if ($release -and !$release.draft) { throw "Release $tag is already published." }
        $upload = @('release', 'upload', $tag, (Join-Path $cache $asset), '--repo', $repository)
        # GitHub can retain a placeholder when a transfer is interrupted.
        if ($existing -and $existing.state -eq 'starter') { $upload += '--clobber' }
        Invoke-GitHub @upload
    }

    $release = Get-PackageRelease $tag
    if (!$release -or $release.name -ne $title -or $release.assets.Count -ne $changes.Count) {
        throw "Unexpected assets in release $tag."
    }
    foreach ($name in $changes) {
        $file = $release.assets | Where-Object { $_.name -eq "Pitaya-$name-v$version.zip" }
        if (!$file -or $file.state -ne 'uploaded' -or $file.digest -ne "sha256:$($packages.$name.SHA256)") {
            throw "GitHub could not verify $name. The manifest has not been updated."
        }
    }
    if ($release.draft) { Invoke-GitHub release edit $tag --repo $repository --draft=false }

    $json = ($packages | ConvertTo-Json) + [Environment]::NewLine
    [IO.File]::WriteAllText("$manifest.tmp", $json, [Text.UTF8Encoding]::new($false))
    [IO.File]::Replace("$manifest.tmp", $manifest, [System.Management.Automation.Language.NullString]::Value)
    Write-Host "Published $tag. Review and commit Dependencies.json."
}

try {
    $action = $env:PITAYA_ACTION
    $version = $env:PITAYA_VERSION
    if ($env:PITAYA_EXTRA -or ($action -eq '--publish' -and (!$version -or $version -notmatch $versionPattern)) -or
        ($action -ne '--publish' -and ($version -or ($action -and $action -ne '--verify')))) {
        throw 'Usage: Setup.bat [--verify | --publish X.Y.Z]'
    }
    $packages = ConvertFrom-Json -InputObject ([IO.File]::ReadAllText($manifest))
    if ($action -eq '--publish') {
        Publish-Packages $packages $version
    }
    else {
        $verify = $action -eq '--verify'
        foreach ($name in $folders.Keys) { Install-PackageFiles $name $packages.$name $verify }
        Sync-RuntimeDlls $verify
        Write-Host 'Pitaya dependencies are ready for Release x64.'
    }
}
catch {
    [Console]::Error.WriteLine("Setup failed: $($_.Exception.Message)")
    exit 1
}
exit 0
