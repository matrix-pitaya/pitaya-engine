#pragma once

#include<Core/Utils/Path.h>
#include<eastl/vector.h>
#include<cstddef>
#include<cstdint>
#include<filesystem>
#include<system_error>

#if defined(PITAYA_PLATFORM_WINDOWS)
#include<winerror.h>
#endif

namespace Pitaya::IO
{
    enum class FileChangeType : uint8_t
    {
        Added,
        Removed,
        Modified,
        Renamed,
        Rescan,
        Invalid
    };
    struct FileChange
    {
        FileChangeType Type = FileChangeType::Invalid;
        std::filesystem::path Path;
        std::filesystem::path Previous;
    };

    enum class FileResult : uint8_t
    {
        Success,
        NotFound,
        AlreadyExists,
        AccessDenied,
        SharingViolation,
        InvalidPath,
        ReadFailed,
        WriteFailed,
        Invalid
    };

    // Read-only sources receive paths relative to their own mount.
    class FileSource
    {
    public:
        virtual ~FileSource() = default;
        virtual FileResult GetSize(const std::filesystem::path& path, uintmax_t& bytes) const = 0;
        virtual FileResult Read(const std::filesystem::path& path, eastl::vector<std::byte>& data, size_t limit) const = 0;
    };

    enum class FileAccess : uint8_t
    {
        Read,
        Write,
        Invalid
    };

    enum class FileWriteMode : uint8_t
    {
        CreateNew,
        Replace,
        Append,
        Invalid
    };

    enum class Directory : uint8_t
    {
        Executable,
        Workspace,
        Asset,
        Engine,
        Project,
        Script,
        Scene,
        Cache,
        Save,
        Invalid
    };
    struct FileMount
    {
        Directory Root;
        const FileSource* Source;
    };

    inline FileResult TranslateFileError(const std::error_code& error) noexcept
    {
        if (!error)
            return FileResult::Success;

#if defined(PITAYA_PLATFORM_WINDOWS)
        if (error.category() == std::system_category())
        {
            switch (error.value())
            {
                case ERROR_SHARING_VIOLATION:
                case ERROR_LOCK_VIOLATION:
                    return FileResult::SharingViolation;
                case ERROR_INVALID_NAME:
                case ERROR_BAD_PATHNAME:
                    return FileResult::InvalidPath;
                case ERROR_FILE_EXISTS:
                case ERROR_ALREADY_EXISTS:
                    return FileResult::AlreadyExists;
            }
        }
#endif

        if (error == std::errc::no_such_file_or_directory)
            return FileResult::NotFound;
        if (error == std::errc::file_exists)
            return FileResult::AlreadyExists;
        if (error == std::errc::permission_denied || error == std::errc::read_only_file_system || error == std::errc::operation_not_permitted)
            return FileResult::AccessDenied;
        if (error == std::errc::invalid_argument || error == std::errc::filename_too_long ||
            error == std::errc::not_a_directory || error == std::errc::is_a_directory)
            return FileResult::InvalidPath;

        return FileResult::WriteFailed;
    }
    inline bool IsVirtualPath(const std::filesystem::path& path) noexcept
    {
        const auto colon = path.native().find(':');
        return colon != path.native().npos && colon > 1;
    }
    inline std::filesystem::path ResolveDependency(const std::filesystem::path& source, const std::filesystem::path& requested)
    {
        if (source.empty() || requested.empty() || requested.native().find(std::filesystem::path::value_type{}) != requested.native().npos)
            return {};

        if (!IsVirtualPath(source))
        {
            if (IsVirtualPath(requested))
                return {};
            const auto root = Pitaya::Core::NormalizePath(source).parent_path();
            if (requested.has_root_path())
                return Pitaya::Core::IsSubPath(requested, root) ? Pitaya::Core::NormalizePath(requested) : std::filesystem::path{};
            return Pitaya::Core::ResolveRelativePath(root, root, requested);
        }

        const auto name = source.generic_u8string();
        const auto separator = name.find(u8":/");
        if (separator == name.npos || requested.has_root_path())
            return {};

        const auto prefix = name.substr(0, separator + 2);
        std::filesystem::path relative;
        if (IsVirtualPath(requested))
        {
            const auto full = requested.generic_u8string();
            if (!full.starts_with(prefix))
                return {};
            relative = full.substr(prefix.size());
        }
        else
        {
            relative = std::filesystem::path(name.substr(prefix.size())).parent_path() / requested;
        }

        relative = relative.lexically_normal();
        if (relative.empty() || relative == "." || relative.has_root_path() || *relative.begin() == ".." ||
            relative.native().find(':') != relative.native().npos)
            return {};
        return prefix + relative.generic_u8string();
    }
}
