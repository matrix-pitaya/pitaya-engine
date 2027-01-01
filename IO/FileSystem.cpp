#include<IO/FileSystem.h>
#include<Core/Allocate/Allocate.h>

#include<atomic>
#include<cerrno>
#include<chrono>
#include<cstdlib>
#include<string>
#include<system_error>
#include<utility>

bool Pitaya::IO::FileSystem::FileWatcher::Start(const std::filesystem::path& root)
{
#if defined(PITAYA_PLATFORM_WINDOWS)
    if (context)
        return true;

    incoming.reserve(32);
    pending.reserve(32);
    published.reserve(32);
    context = Pitaya::Core::New<WatchContext>(std::filesystem::absolute(root));
    context->Event = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (context->Event && context->BeginRead())
        return true;

    Stop();
#endif
    return false;
}
void Pitaya::IO::FileSystem::FileWatcher::Stop() noexcept
{
#if defined(PITAYA_PLATFORM_WINDOWS)
    if (context)
    {
        if (context->Pending)
        {
            // Cancellation is asynchronous. Keep the buffer and OVERLAPPED alive until completion.
            ::CancelIoEx(context->Directory, &context->Request);
            DWORD bytes = 0;
            ::GetOverlappedResult(context->Directory, &context->Request, &bytes, TRUE);
        }
        context->CloseDirectory();
        if (context->Event)
            ::CloseHandle(context->Event);
        Pitaya::Core::Delete(context);
        context = nullptr;
    }
#endif
    incoming.clear();
    pending.clear();
    published.clear();
}
bool Pitaya::IO::FileSystem::FileWatcher::PollChanges()
{
#if defined(PITAYA_PLATFORM_WINDOWS)
    if (!context->Pending)
    {
        const auto now = std::chrono::steady_clock::now();
        if (now < context->RetryAt)
            return true;

        if (!context->BeginRead())
        {
            context->RetryAt = now + std::chrono::seconds(1);
            return true;
        }
        // Reconcile the gap once when the directory becomes available again.
        return false;
    }

    DWORD bytes = 0;
    const bool complete = ::GetOverlappedResult(context->Directory, &context->Request, &bytes, FALSE) != FALSE;
    if (!complete && ::GetLastError() == ERROR_IO_INCOMPLETE)
        return true;

    context->Pending = false;
    if (!complete)
        context->CloseDirectory();

    const bool valid = complete && context->Collect(bytes, incoming);
    if (!context->BeginRead())
    {
        context->RetryAt = std::chrono::steady_clock::now() + std::chrono::seconds(1);
        return false;
    }
    return valid;
#else
    return true;
#endif
}

bool Pitaya::IO::FileSystem::Exists(const std::filesystem::path& path) const
{
    const auto location = LocateFile(path, FileAccess::Read);
    if (location.Source)
    {
        uintmax_t size;
        return location.Source->GetSize(location.Path, size) == FileResult::Success;
    }

    std::error_code error;
    return !location.Path.empty() && std::filesystem::exists(location.Path, error);
}
bool Pitaya::IO::FileSystem::IsFile(const std::filesystem::path& path) const
{
    const auto location = LocateFile(path, FileAccess::Read);
    if (location.Source)
    {
        uintmax_t size;
        return location.Source->GetSize(location.Path, size) == FileResult::Success;
    }

    std::error_code error;
    return !location.Path.empty() && std::filesystem::is_regular_file(location.Path, error);
}
bool Pitaya::IO::FileSystem::IsDirectory(const std::filesystem::path& path) const
{
    const auto directory = GetNativePath(path, FileAccess::Read);
    std::error_code error;
    return !directory.empty() && std::filesystem::is_directory(directory, error);
}
Pitaya::IO::FileResult Pitaya::IO::FileSystem::GetFileSize(const std::filesystem::path& path, uintmax_t& size) const
{
    const auto location = LocateFile(path, FileAccess::Read);
    if (location.Path.empty())
        return FileResult::InvalidPath;
    if (location.Source)
        return location.Source->GetSize(location.Path, size);

    std::error_code error;
    if (!std::filesystem::is_regular_file(location.Path, error))
        return error ? TranslateFileError(error) : FileResult::InvalidPath;
    const auto bytes = std::filesystem::file_size(location.Path, error);
    if (!error)
        size = bytes;
    return TranslateFileError(error);
}
Pitaya::IO::FileResult Pitaya::IO::FileSystem::GetLastWriteTime(const std::filesystem::path& path, std::filesystem::file_time_type& time) const
{
    const auto file = GetNativePath(path, FileAccess::Read);
    if (file.empty())
        return FileResult::InvalidPath;

    std::error_code error;
    const auto value = std::filesystem::last_write_time(file, error);
    if (!error)
        time = value;
    return TranslateFileError(error);
}
Pitaya::IO::FileResult Pitaya::IO::FileSystem::CreateDirectories(const std::filesystem::path& path) const
{
    const auto directory = GetNativePath(path, FileAccess::Write);
    if (directory.empty())
        return FileResult::InvalidPath;

    std::error_code error;
    std::filesystem::create_directories(directory, error);
    return TranslateFileError(error);
}
Pitaya::IO::FileResult Pitaya::IO::FileSystem::CopyFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace) const
{
    const auto from = GetNativePath(source, FileAccess::Read);
    const auto to = GetNativePath(target, FileAccess::Write);
    if (from.empty() || to.empty())
        return FileResult::InvalidPath;

    std::error_code error;
    std::filesystem::copy_file(from, to, replace ? std::filesystem::copy_options::overwrite_existing : std::filesystem::copy_options::none, error);
    return TranslateFileError(error);
}
Pitaya::IO::FileResult Pitaya::IO::FileSystem::MoveFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace) const
{
    const auto from = GetNativePath(source, FileAccess::Write);
    const auto to = GetNativePath(target, FileAccess::Write);
    return from.empty() || to.empty() ? FileResult::InvalidPath : FileWriter::MoveNativeFile(from, to, replace);
}
Pitaya::IO::FileResult Pitaya::IO::FileSystem::RemoveFile(const std::filesystem::path& path) const
{
    const auto file = GetNativePath(path, FileAccess::Write);
    std::error_code error;
    if (file.empty() || std::filesystem::is_directory(file, error))
        return FileResult::InvalidPath;
    if (std::filesystem::remove(file, error))
        return FileResult::Success;
    return error ? TranslateFileError(error) : FileResult::NotFound;
}
Pitaya::IO::FileResult Pitaya::IO::FileSystem::EnumerateDirectory(const std::filesystem::path& path, bool recursive,
    std::filesystem::directory_options options, void* context, bool (*visit)(void*, const std::filesystem::directory_entry&)) const
{
    const auto root = GetNativePath(path, FileAccess::Read);
    if (root.empty())
        return FileResult::InvalidPath;

    std::error_code error;
    const auto enumerate = [&]<typename Iterator>(Iterator it)
    {
        for (; !error && it != Iterator{}; it.increment(error))
        {
            const auto status = it->symlink_status(error);
            if (error)
                break;
            if (std::filesystem::is_symlink(status))
                continue;
            if (!visit(context, *it))
                return FileResult::ReadFailed;
        }
        if (!error)
            return FileResult::Success;
        return error == std::errc::no_such_file_or_directory ? FileResult::NotFound : FileResult::ReadFailed;
    };

    if (recursive)
        return enumerate(std::filesystem::recursive_directory_iterator(root, options, error));
    return enumerate(std::filesystem::directory_iterator(root, options, error));
}

Pitaya::IO::FileResult Pitaya::IO::FileSystem::OpenNativeRead(const std::filesystem::path& path, std::ifstream& stream, bool atEnd)
{
    stream.open(path, atEnd ? std::ios::binary | std::ios::ate : std::ios::binary);
    if (stream)
        return FileResult::Success;
    const auto error = TranslateFileError(std::error_code(errno, std::generic_category()));
    return error == FileResult::Success || error == FileResult::WriteFailed ? FileResult::ReadFailed : error;
}
Pitaya::IO::FileResult Pitaya::IO::FileSystem::OpenRead(const std::filesystem::path& path, std::ifstream& stream, bool atEnd) const
{
    const auto file = GetNativePath(path, FileAccess::Read);
    return file.empty() ? FileResult::InvalidPath : OpenNativeRead(file, stream, atEnd);
}
Pitaya::IO::FileResult Pitaya::IO::FileSystem::OpenWrite(const std::filesystem::path& path, FileWriter& writer, FileWriteMode mode) const
{
    if (writer.stream || !writer.temporary.empty() || mode == FileWriteMode::Invalid)
        return FileResult::Invalid;

    writer.target = GetNativePath(path, FileAccess::Write);
    if (!writer.target.has_filename())
        return FileResult::InvalidPath;

    writer.mode = mode;
    const bool append = writer.mode == FileWriteMode::Append;
    if (!append && writer.mode != FileWriteMode::CreateNew && writer.mode != FileWriteMode::Replace)
        return FileResult::Invalid;

    // The exclusive open decides ownership, even across processes.
    static std::atomic<uint64_t> sequence{ static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()) };
    for (size_t attempt = 0; attempt < 16; ++attempt)
    {
        std::filesystem::path candidate;
        if (!append)
        {
            const auto index = sequence.fetch_add(1, std::memory_order_relaxed);
            candidate = writer.target.parent_path() / (".pitaya-" + std::to_string(index) + ".tmp");
        }
        const auto& output = append ? writer.target : candidate;
#if defined(PITAYA_PLATFORM_WINDOWS)
        const auto error = _wfopen_s(&writer.stream, output.c_str(), append ? L"ab" : L"wbx");
#else
        writer.stream = std::fopen(output.c_str(), append ? "ab" : "wbx");
        const int error = writer.stream ? 0 : errno;
#endif
        if (writer.stream)
        {
            writer.temporary.swap(candidate);
            return FileResult::Success;
        }
        if (!append && error == EEXIST)
            continue;
#if defined(PITAYA_PLATFORM_WINDOWS)
        unsigned long code = 0;
        if (error == EACCES && !_get_doserrno(&code) && (code == ERROR_SHARING_VIOLATION || code == ERROR_LOCK_VIOLATION))
            return FileResult::SharingViolation;
#endif
        return TranslateFileError(std::error_code(error, std::generic_category()));
    }
    return FileResult::AlreadyExists;
}
