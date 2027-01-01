#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>
#include<Core/Utils/Path.h>
#include<Core/Utils/Type.h>
#include<Context/Common/Module.h>
#include<Hook/def.h>
#include<IO/Common/FileWriter.h>
#include<Log/Common/FuncTable.h>

#include<algorithm>
#include<array>
#include<chrono>
#include<cstddef>
#include<fstream>
#include<span>
#include<string_view>
#include<utility>
#include<eastl/vector.h>

#if defined(PITAYA_PLATFORM_WINDOWS)
#include<Core/Utils/System.h>
#endif

namespace Pitaya::IO
{
    class FileSystem
    {
    public:
        struct Factory
        {
            friend class Pitaya::Engine::Module<FileSystem>;
        private:
            static FileSystem* Create()
            {
                return PITAYA_NEW(FileSystem);
            }
            static void Destroy(FileSystem* fileSystem)
            {
                PITAYA_DELETE(fileSystem);
            }
            static bool Initialize(FileSystem* fileSystem, const std::filesystem::path& executable, const std::filesystem::path& workspace, std::span<const FileMount> sources = {})
            {
                return fileSystem->Initialize(executable, workspace, sources);
            }
            static void Release(FileSystem* fileSystem)
            {
                fileSystem->Release();
            }
            static bool Startup(FileSystem* fileSystem)
            {
                return fileSystem->Startup();
            }
            static void Shutdown(FileSystem* fileSystem)
            {
                fileSystem->Shutdown();
            }
        };
        struct Callback
        {
            friend class Pitaya::Engine::Module<FileSystem>;
        private:
            static void OnCreateCompleted(FileSystem*) noexcept
            {

            }
            static void OnCreateFailed(FileSystem*) noexcept
            {

            }
            static void OnDestroyCompleted() noexcept
            {

            }
            static void OnDestroyFailed() noexcept
            {

            }
            static void OnInitializeCompleted(FileSystem*) noexcept
            {

            }
            static void OnInitializeFailed(FileSystem*) noexcept
            {

            }
            static void OnReleaseCompleted(FileSystem*) noexcept
            {

            }
            static void OnReleaseFailed(FileSystem*) noexcept
            {

            }
            static void OnStartupCompleted(FileSystem*) noexcept
            {

            }
            static void OnStartupFailed(FileSystem* fileSystem) noexcept
            {
                fileSystem->Shutdown();
            }
            static void OnShutdownCompleted(FileSystem*) noexcept
            {

            }
            static void OnShutdownFailed(FileSystem*) noexcept
            {

            }
        };

    private:
        FileSystem() = default;
        ~FileSystem() = default;

    public:
        FileSystem(const FileSystem&) = delete;
        FileSystem& operator=(const FileSystem&) = delete;
        FileSystem(FileSystem&&) = delete;
        FileSystem& operator=(FileSystem&&) = delete;

    private:
        struct FileLocation
        {
            std::filesystem::path Path;
            const FileSource* Source = nullptr;
        };
        class MountTable
        {
        private:
            struct Mount
            {
                Directory Root;
                const char8_t* Prefix;
                bool ReadOnly;
            };

        public:
            inline bool Initialize(const std::filesystem::path& executable, const std::filesystem::path& workspace, std::span<const FileMount> sources)
            {
                if (!executable.is_absolute() || !workspace.is_absolute())
                    return false;

                providers.fill(nullptr);
                for (const auto& source : sources)
                {
                    const auto index = static_cast<size_t>(source.Root);
                    if (source.Root < Directory::Engine || index >= providers.size() || !source.Source || providers[index])
                        return false;
                    providers[index] = source.Source;
                }

                const auto asset = workspace / "Asset";
                roots = { executable, workspace, asset, executable / "resource", asset / "Resource",
                    asset / "Script", asset / "Scene", workspace / "Library" / "Artifacts", workspace / "Save" };
                for (auto& root : roots)
                {
                    root = Pitaya::Core::NormalizePath(root);
                    if (root.empty())
                        return false;
                }

                for (const auto& mount : Mounts)
                {
                    const auto& root = GetRoot(mount.Root);
                    const auto parent = mount.Root == Directory::Engine ? Directory::Executable : Directory::Workspace;
                    if (!Pitaya::Core::ContainsPath(GetRoot(parent), root))
                        return false;
                    for (const auto& other : Mounts)
                        if (mount.Root != other.Root && (Pitaya::Core::PathKey(root) == Pitaya::Core::PathKey(GetRoot(other.Root)) || Pitaya::Core::ContainsPath(GetRoot(other.Root), root)))
                            return false;
                }
                return true;
            }
            inline FileLocation Resolve(const std::filesystem::path& path, FileAccess access) const
            {
                auto name = path.u8string();
                std::replace(name.begin(), name.end(), u8'\\', u8'/');
                for (const auto& mount : Mounts)
                {
                    const std::u8string_view prefix = mount.Prefix;
                    if (!name.starts_with(prefix))
                        continue;
                    if (access == FileAccess::Invalid || (access == FileAccess::Write && mount.ReadOnly))
                        return {};

                    const std::filesystem::path relative(name.substr(prefix.size()));
                    for (const auto& part : relative)
                        if (part == "..")
                            return {};

                    const auto& root = GetRoot(mount.Root);
                    if (relative.empty() || relative.has_root_path() || relative.native().find(':') != std::filesystem::path::string_type::npos)
                        return {};
                    if (relative.native().find(std::filesystem::path::value_type{}) != std::filesystem::path::string_type::npos)
                        return {};
                    if (const auto* provider = providers[static_cast<size_t>(mount.Root)])
                    {
                        auto file = relative.lexically_normal();
                        if (access != FileAccess::Read || file == ".")
                            return {};
                        return { std::move(file), provider };
                    }
                    auto resolved = Pitaya::Core::NormalizePath(root / relative);
                    if (Pitaya::Core::ContainsPath(root, resolved))
                        return { std::move(resolved), nullptr };
                    return {};
                }
                return {};
            }
            inline bool Transform(const std::filesystem::path& path, const std::filesystem::path& base, std::filesystem::path& result) const
            {
                if (path.empty() || (!path.is_absolute() && !base.is_absolute()))
                    return false;

                const auto source = Pitaya::Core::NormalizePath(base / path);
                if (source.empty())
                    return false;

                for (const auto& mount : Mounts)
                {
                    const auto& root = GetRoot(mount.Root);
                    if (providers[static_cast<size_t>(mount.Root)] || !Pitaya::Core::ContainsPath(root, source))
                        continue;

                    const auto relative = source.native().substr(root.native().size() + 1);
                    result = mount.Prefix + std::filesystem::path(relative).generic_u8string();
                    return true;
                }
                return false;
            }
            inline const std::filesystem::path& GetRoot(Directory directory) const
            {
                return roots.at(static_cast<size_t>(directory));
            }

        private:
            inline static constexpr std::array<Mount, 6> Mounts =
            {{
                { Directory::Engine, u8"engine:/", true },
                { Directory::Project, u8"project:/", false },
                { Directory::Script, u8"script:/", false },
                { Directory::Scene, u8"scene:/", false },
                { Directory::Cache, u8"cache:/", false },
                { Directory::Save, u8"save:/", false }
            }};

        private:
            std::array<const FileSource*, static_cast<size_t>(Directory::Invalid)> providers = {};
            std::array<std::filesystem::path, static_cast<size_t>(Directory::Invalid)> roots = {};
        };
        class FileWatcher
        {
        private:
            struct WatchContext
            {
#if defined(PITAYA_PLATFORM_WINDOWS)
            public:
                explicit WatchContext(std::filesystem::path root) : Root(std::move(root)) {}

            public:
                inline bool BeginRead()
                {
                    if (Directory == INVALID_HANDLE_VALUE)
                    {
                        Directory = ::CreateFileW(Root.c_str(), FILE_LIST_DIRECTORY,
                            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                            FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, nullptr);
                        if (Directory == INVALID_HANDLE_VALUE)
                            return false;
                    }

                    Request = {};
                    Request.hEvent = Event;
                    constexpr DWORD filter = FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
                        FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SIZE;
                    Pending = ::ReadDirectoryChangesW(Directory, Buffer.data(), static_cast<DWORD>(Buffer.size()),
                        TRUE, filter, nullptr, &Request, nullptr) != FALSE;
                    if (!Pending)
                        CloseDirectory();
                    return Pending;
                }
                inline void CloseDirectory() noexcept
                {
                    if (Directory != INVALID_HANDLE_VALUE)
                    {
                        ::CloseHandle(Directory);
                        Directory = INVALID_HANDLE_VALUE;
                    }
                }
                inline bool Collect(DWORD bytes, eastl::vector<Pitaya::IO::FileChange>& changes) const
                {
                    // A zero-byte completion means the system discarded the notification buffer.
                    constexpr size_t header = offsetof(FILE_NOTIFY_INFORMATION, FileName);
                    size_t offset = 0;
                    bool previousWasOldName = false;
                    while (bytes - offset >= header)
                    {
                        const auto* entry = reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(Buffer.data() + offset);
                        if (entry->FileNameLength > bytes - offset - header || entry->FileNameLength % sizeof(wchar_t))
                            return false;

                        auto path = Root / std::wstring_view(entry->FileName, entry->FileNameLength / sizeof(wchar_t));
                        switch (entry->Action)
                        {
                            case FILE_ACTION_ADDED:
                                changes.push_back({ Pitaya::IO::FileChangeType::Added, std::move(path), {} });
                                break;

                            case FILE_ACTION_REMOVED:
                            case FILE_ACTION_RENAMED_OLD_NAME:
                                changes.push_back({ Pitaya::IO::FileChangeType::Removed, std::move(path), {} });
                                break;

                            case FILE_ACTION_MODIFIED:
                                changes.push_back({ Pitaya::IO::FileChangeType::Modified, std::move(path), {} });
                                break;

                            case FILE_ACTION_RENAMED_NEW_NAME:
                                if (previousWasOldName)
                                {
                                    auto& change = changes.back();
                                    change.Type = Pitaya::IO::FileChangeType::Renamed;
                                    change.Previous = std::move(change.Path);
                                    change.Path = std::move(path);
                                }
                                else
                                {
                                    changes.push_back({ Pitaya::IO::FileChangeType::Added, std::move(path), {} });
                                }
                                break;

                            default:
                                return false;
                        }

                        previousWasOldName = entry->Action == FILE_ACTION_RENAMED_OLD_NAME;
                        if (!entry->NextEntryOffset)
                            return true;
                        if (entry->NextEntryOffset > bytes - offset || entry->NextEntryOffset % alignof(FILE_NOTIFY_INFORMATION))
                            return false;
                        offset += entry->NextEntryOffset;
                    }
                    return false;
                }

            public:
                std::filesystem::path Root;
                HANDLE Directory = INVALID_HANDLE_VALUE;
                HANDLE Event = nullptr;
                OVERLAPPED Request = {};
                alignas(DWORD) std::array<std::byte, 64 * 1024> Buffer = {};
                bool Pending = false;
                std::chrono::steady_clock::time_point RetryAt = {};
#endif
            };

        public:
            bool Start(const std::filesystem::path& root);
            void Stop() noexcept;

        public:
            inline void Synchronize()
            {
                published.clear();
                if (!context)
                    return;

                incoming.clear();
                const bool complete = PollChanges();
                if (complete && incoming.empty() && pending.empty())
                    return;

                const auto now = std::chrono::steady_clock::now();
                if (pending.empty())
                    deadline = now + std::chrono::milliseconds(300);
                if (!complete)
                {
                    Rescan();
                }
                else if (!incoming.empty())
                {
                    for (auto& change : incoming)
                        Queue(std::move(change));
                    lastChange = now;
                }

                if (!pending.empty() && (pending.front().Type == FileChangeType::Rescan || now >= deadline || now - lastChange >= std::chrono::milliseconds(75)))
                    published.swap(pending);
            }
            inline std::span<const FileChange> GetChanges() const noexcept
            {
                return { published.data(), published.size() };
            }

        private:
            inline void Rescan()
            {
                pending.clear();
                pending.push_back({ FileChangeType::Rescan, {}, {} });
            }
            inline void Queue(FileChange&& change)
            {
                if (!pending.empty() && pending.front().Type == FileChangeType::Rescan)
                    return;

                const auto ignored = [](const std::filesystem::path& file)
                {
                    const auto extension = Pitaya::Core::PathKey(file.extension());
                    return extension == ".tmp" || extension == ".meta";
                };
                if (change.Type == FileChangeType::Renamed)
                {
                    if (ignored(change.Previous))
                    {
                        change.Previous.clear();
                        change.Type = FileChangeType::Modified;
                    }
                    else if (ignored(change.Path))
                    {
                        change.Path = std::move(change.Previous);
                        change.Previous.clear();
                        change.Type = FileChangeType::Removed;
                    }
                }
                if (ignored(change.Path))
                    return;

                // A burst of writes to one path should trigger only one import.
                for (auto& item : pending)
                {
                    if (item.Path != change.Path)
                        continue;

                    if (change.Type == FileChangeType::Modified && item.Type != FileChangeType::Removed)
                        return;
                    if (item.Type == FileChangeType::Removed && change.Type == FileChangeType::Added)
                        change.Type = FileChangeType::Modified;
                    if (item.Type != FileChangeType::Renamed)
                    {
                        item = std::move(change);
                        return;
                    }
                }
                if (pending.size() >= 512)
                    Rescan();
                else
                    pending.push_back(std::move(change));
            }

        private:
            bool PollChanges();

        private:
            WatchContext* context = nullptr;
            eastl::vector<FileChange> incoming;
            eastl::vector<FileChange> pending;
            eastl::vector<FileChange> published;
            std::chrono::steady_clock::time_point deadline = {};
            std::chrono::steady_clock::time_point lastChange = {};
        };

    private:
        inline bool Initialize(const std::filesystem::path& executable, const std::filesystem::path& workspace, std::span<const FileMount> sources = {})
        {
            return mountTable.Initialize(executable, workspace, sources);
        }
        inline void Release()
        {
            mountTable = {};
        }
        inline bool Startup()
        {
            // Start before AssetHub scans the project so changes during discovery are queued.
            if (INVOKE_SHOULDWATCHFILES_HOOK)
            {
                const auto& root = mountTable.GetRoot(Directory::Asset);
                if (CreateDirectories(root) != FileResult::Success || !watcher.Start(root))
                    Pitaya::Log::Warning("Asset folder notifications unavailable. Manual reimport remains available.");
            }
            return true;
        }
        inline void Shutdown() noexcept
        {
            watcher.Stop();
        }

    public:
        inline void Synchronize(Pitaya::Core::PassKey<Pitaya::Engine::Engine>)
        {
            watcher.Synchronize();
        }

    public:
        inline std::span<const FileChange> GetFileChanges() const noexcept
        {
            return watcher.GetChanges();
        }
        inline const std::filesystem::path& GetRoot(Directory directory) const
        {
            return mountTable.GetRoot(directory);
        }
        inline std::filesystem::path GetNativePath(const std::filesystem::path& path, FileAccess access) const
        {
            auto location = LocateFile(path, access);
            return location.Source ? std::filesystem::path{} : std::move(location.Path);
        }
        inline std::filesystem::path ResolvePath(const std::filesystem::path& path, FileAccess access) const
        {
            return IsVirtualPath(path) ? GetNativePath(path, access) : std::filesystem::path{};
        }
        inline bool TransformToVirtualPath(const std::filesystem::path& path, const std::filesystem::path& base, std::filesystem::path& result) const
        {
            return mountTable.Transform(path, base, result);
        }

    public:
        bool Exists(const std::filesystem::path& path) const;
        bool IsFile(const std::filesystem::path& path) const;
        bool IsDirectory(const std::filesystem::path& path) const;
        FileResult GetFileSize(const std::filesystem::path& path, uintmax_t& size) const;
        FileResult GetLastWriteTime(const std::filesystem::path& path, std::filesystem::file_time_type& time) const;
        FileResult CreateDirectories(const std::filesystem::path& path) const;
        FileResult CopyFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace) const;
        FileResult MoveFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace) const;
        FileResult RemoveFile(const std::filesystem::path& path) const;
        FileResult EnumerateDirectory(const std::filesystem::path& path, bool recursive, std::filesystem::directory_options options,
            void* context, bool (*visit)(void*, const std::filesystem::directory_entry&)) const;

    public:
        FileResult OpenRead(const std::filesystem::path& path, std::ifstream& stream, bool atEnd) const;
        FileResult OpenWrite(const std::filesystem::path& path, FileWriter& writer, FileWriteMode mode) const;
        template<typename Buffer>
            requires (Pitaya::Core::StringType<Buffer> || std::same_as<Buffer, eastl::vector<std::byte>>)
        inline FileResult Read(const std::filesystem::path& path, Buffer& data, size_t limit) const
        {
            const auto location = LocateFile(path, FileAccess::Read);
            if (location.Path.empty())
                return FileResult::InvalidPath;

            if (location.Source)
            {
                eastl::vector<std::byte> bytes;
                const auto result = location.Source->Read(location.Path, bytes, limit);
                if (result != FileResult::Success)
                    return result;
                if (bytes.size() > limit)
                    return FileResult::ReadFailed;

                if constexpr (std::same_as<Buffer, eastl::vector<std::byte>>)
                    data = std::move(bytes);
                else if (bytes.empty())
                    data.clear();
                else
                    data.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
                return FileResult::Success;
            }

            std::ifstream stream;
            const auto result = OpenNativeRead(location.Path, stream, true);
            if (result != FileResult::Success)
                return result;

            const std::streamoff bytes = stream.tellg();
            if (bytes < 0 || static_cast<uintmax_t>(bytes) > limit || static_cast<uintmax_t>(bytes) > SIZE_MAX - 2 || !stream.seekg(0))
                return FileResult::ReadFailed;

            data.resize(static_cast<size_t>(bytes));
            if (bytes && !stream.read(reinterpret_cast<char*>(data.data()), bytes))
            {
                data.clear();
                return FileResult::ReadFailed;
            }
            return FileResult::Success;
        }
        inline FileResult WriteBinary(const std::filesystem::path& path, std::span<const std::byte> data, FileWriteMode mode) const
        {
            FileWriter writer;
            const auto result = OpenWrite(path, writer, mode);
            if (result != FileResult::Success)
                return result;
            if (!writer.Write(data.data(), data.size()))
                return FileResult::WriteFailed;
            return writer.Commit();
        }

    private:
        inline FileLocation LocateFile(const std::filesystem::path& path, FileAccess access) const
        {
            const auto& name = path.native();
            if (name.empty() || access == FileAccess::Invalid || name.find(std::filesystem::path::value_type{}) != name.npos)
                return {};

            const auto colon = name.find(':');
            if (colon == name.npos)
                return { path, nullptr };
            if (colon > 1)
                return mountTable.Resolve(path, access);

            // Only a native absolute drive path may use a single-letter prefix.
            if (colon == 1 && path.has_root_name() && path.is_absolute() && name.find(':', 2) == name.npos)
                return { path, nullptr };
            return {};
        }
        static FileResult OpenNativeRead(const std::filesystem::path& path, std::ifstream& stream, bool atEnd);

    private:
        MountTable mountTable;
        FileWatcher watcher;
    };
}
