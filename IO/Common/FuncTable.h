#pragma once

#include<Context/Context.h>
#include<IO/Common/FileType.h>
#include<IO/Common/FileWriter.h>
#include<Core/Utils/Type.h>
#include<fstream>
#include<span>

namespace Pitaya::Engine
{
    template<>
    struct FuncTable<Pitaya::IO::FileSystem>
    {
        friend class Pitaya::Engine::Engine;

    private:
        FuncTable() = default;
        ~FuncTable() = default;

    public:
        FuncTable(const FuncTable&) = delete;
        FuncTable& operator=(const FuncTable&) = delete;
        FuncTable(FuncTable&&) = delete;
        FuncTable& operator=(FuncTable&&) = delete;

    public:
        inline bool Verify() const
        {
            if (!OnGetFileChanges) { throw std::runtime_error("FuncTable miss [IO::GetFileChanges] Function!"); }
            if (!OnGetRoot) { throw std::runtime_error("FuncTable miss [IO::GetRoot] Function!"); }
            if (!OnGetNativePath) { throw std::runtime_error("FuncTable miss [IO::GetNativePath] Function!"); }
            if (!OnResolvePath) { throw std::runtime_error("FuncTable miss [IO::ResolvePath] Function!"); }
            if (!OnTransformToVirtualPath) { throw std::runtime_error("FuncTable miss [IO::TransformToVirtualPath] Function!"); }
            if (!OnExists) { throw std::runtime_error("FuncTable miss [IO::Exists] Function!"); }
            if (!OnIsFile) { throw std::runtime_error("FuncTable miss [IO::IsFile] Function!"); }
            if (!OnIsDirectory) { throw std::runtime_error("FuncTable miss [IO::IsDirectory] Function!"); }
            if (!OnGetFileSize) { throw std::runtime_error("FuncTable miss [IO::GetFileSize] Function!"); }
            if (!OnGetLastWriteTime) { throw std::runtime_error("FuncTable miss [IO::GetLastWriteTime] Function!"); }
            if (!OnCreateDirectories) { throw std::runtime_error("FuncTable miss [IO::CreateDirectories] Function!"); }
            if (!OnCopyFileTo) { throw std::runtime_error("FuncTable miss [IO::CopyFileTo] Function!"); }
            if (!OnMoveFileTo) { throw std::runtime_error("FuncTable miss [IO::MoveFileTo] Function!"); }
            if (!OnRemoveFile) { throw std::runtime_error("FuncTable miss [IO::RemoveFile] Function!"); }
            if (!OnEnumerateDirectory) { throw std::runtime_error("FuncTable miss [IO::EnumerateDirectory] Function!"); }
            if (!OnOpenRead) { throw std::runtime_error("FuncTable miss [IO::OpenRead] Function!"); }
            if (!OnOpenWrite) { throw std::runtime_error("FuncTable miss [IO::OpenWrite] Function!"); }
            if (!OnReadBinary) { throw std::runtime_error("FuncTable miss [IO::ReadBinary] Function!"); }
            if (!OnReadText) { throw std::runtime_error("FuncTable miss [IO::ReadText] Function!"); }
            if (!OnReadEASTLText) { throw std::runtime_error("FuncTable miss [IO::ReadEASTLText] Function!"); }
            if (!OnWriteBinary) { throw std::runtime_error("FuncTable miss [IO::WriteBinary] Function!"); }
            return true;
        }
        inline void Nullify() noexcept
        {
            OnGetFileChanges = nullptr;
            OnGetRoot = nullptr;
            OnGetNativePath = nullptr;
            OnResolvePath = nullptr;
            OnTransformToVirtualPath = nullptr;
            OnExists = nullptr;
            OnIsFile = nullptr;
            OnIsDirectory = nullptr;
            OnGetFileSize = nullptr;
            OnGetLastWriteTime = nullptr;
            OnCreateDirectories = nullptr;
            OnCopyFileTo = nullptr;
            OnMoveFileTo = nullptr;
            OnRemoveFile = nullptr;
            OnEnumerateDirectory = nullptr;
            OnOpenRead = nullptr;
            OnOpenWrite = nullptr;
            OnReadBinary = nullptr;
            OnReadText = nullptr;
            OnReadEASTLText = nullptr;
            OnWriteBinary = nullptr;
        }

    public:
        inline std::span<const Pitaya::IO::FileChange> InvokeOnGetFileChanges() const
        {
            return OnGetFileChanges();
        }
        inline const std::filesystem::path& InvokeOnGetRoot(Pitaya::IO::Directory directory) const
        {
            return OnGetRoot(directory);
        }
        inline std::filesystem::path InvokeOnGetNativePath(const std::filesystem::path& path, Pitaya::IO::FileAccess access) const
        {
            return OnGetNativePath(path, access);
        }
        inline std::filesystem::path InvokeOnResolvePath(const std::filesystem::path& path, Pitaya::IO::FileAccess access) const
        {
            return OnResolvePath(path, access);
        }
        inline bool InvokeOnTransformToVirtualPath(const std::filesystem::path& path, const std::filesystem::path& base, std::filesystem::path& result) const
        {
            return OnTransformToVirtualPath(path, base, result);
        }
        inline bool InvokeOnExists(const std::filesystem::path& path) const
        {
            return OnExists(path);
        }
        inline bool InvokeOnIsFile(const std::filesystem::path& path) const
        {
            return OnIsFile(path);
        }
        inline bool InvokeOnIsDirectory(const std::filesystem::path& path) const
        {
            return OnIsDirectory(path);
        }
        inline Pitaya::IO::FileResult InvokeOnGetFileSize(const std::filesystem::path& path, uintmax_t& size) const
        {
            return OnGetFileSize(path, size);
        }
        inline Pitaya::IO::FileResult InvokeOnGetLastWriteTime(const std::filesystem::path& path, std::filesystem::file_time_type& time) const
        {
            return OnGetLastWriteTime(path, time);
        }
        inline Pitaya::IO::FileResult InvokeOnCreateDirectories(const std::filesystem::path& path) const
        {
            return OnCreateDirectories(path);
        }
        inline Pitaya::IO::FileResult InvokeOnCopyFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace) const
        {
            return OnCopyFileTo(source, target, replace);
        }
        inline Pitaya::IO::FileResult InvokeOnMoveFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace) const
        {
            return OnMoveFileTo(source, target, replace);
        }
        inline Pitaya::IO::FileResult InvokeOnRemoveFile(const std::filesystem::path& path) const
        {
            return OnRemoveFile(path);
        }
        inline Pitaya::IO::FileResult InvokeOnEnumerateDirectory(const std::filesystem::path& path, bool recursive, std::filesystem::directory_options options,
            void* context, bool (*visit)(void*, const std::filesystem::directory_entry&)) const
        {
            return OnEnumerateDirectory(path, recursive, options, context, visit);
        }
        inline Pitaya::IO::FileResult InvokeOnOpenRead(const std::filesystem::path& path, std::ifstream& stream, bool atEnd) const
        {
            return OnOpenRead(path, stream, atEnd);
        }
        inline Pitaya::IO::FileResult InvokeOnOpenWrite(const std::filesystem::path& path, Pitaya::IO::FileWriter& writer, Pitaya::IO::FileWriteMode mode) const
        {
            return OnOpenWrite(path, writer, mode);
        }
        inline Pitaya::IO::FileResult InvokeOnReadBinary(const std::filesystem::path& path, eastl::vector<std::byte>& data, size_t limit) const
        {
            return OnReadBinary(path, data, limit);
        }
        inline Pitaya::IO::FileResult InvokeOnReadText(const std::filesystem::path& path, std::string& text, size_t limit) const
        {
            return OnReadText(path, text, limit);
        }
        inline Pitaya::IO::FileResult InvokeOnReadText(const std::filesystem::path& path, eastl::string& text, size_t limit) const
        {
            return OnReadEASTLText(path, text, limit);
        }
        inline Pitaya::IO::FileResult InvokeOnWriteBinary(const std::filesystem::path& path, std::span<const std::byte> data, Pitaya::IO::FileWriteMode mode) const
        {
            return OnWriteBinary(path, data, mode);
        }

    private:
        std::span<const Pitaya::IO::FileChange> (ENGINE_CALL *OnGetFileChanges)() = nullptr;
        const std::filesystem::path& (ENGINE_CALL *OnGetRoot)(Pitaya::IO::Directory directory) = nullptr;
        std::filesystem::path (ENGINE_CALL *OnGetNativePath)(const std::filesystem::path& path, Pitaya::IO::FileAccess access) = nullptr;
        std::filesystem::path (ENGINE_CALL *OnResolvePath)(const std::filesystem::path& path, Pitaya::IO::FileAccess access) = nullptr;
        bool (ENGINE_CALL *OnTransformToVirtualPath)(const std::filesystem::path& path, const std::filesystem::path& base, std::filesystem::path& result) = nullptr;
        bool (ENGINE_CALL *OnExists)(const std::filesystem::path& path) = nullptr;
        bool (ENGINE_CALL *OnIsFile)(const std::filesystem::path& path) = nullptr;
        bool (ENGINE_CALL *OnIsDirectory)(const std::filesystem::path& path) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnGetFileSize)(const std::filesystem::path& path, uintmax_t& size) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnGetLastWriteTime)(const std::filesystem::path& path, std::filesystem::file_time_type& time) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnCreateDirectories)(const std::filesystem::path& path) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnCopyFileTo)(const std::filesystem::path& source, const std::filesystem::path& target, bool replace) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnMoveFileTo)(const std::filesystem::path& source, const std::filesystem::path& target, bool replace) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnRemoveFile)(const std::filesystem::path& path) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnEnumerateDirectory)(const std::filesystem::path& path, bool recursive, std::filesystem::directory_options options,
            void* context, bool (*visit)(void*, const std::filesystem::directory_entry&)) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnOpenRead)(const std::filesystem::path& path, std::ifstream& stream, bool atEnd) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnOpenWrite)(const std::filesystem::path& path, Pitaya::IO::FileWriter& writer, Pitaya::IO::FileWriteMode mode) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnReadBinary)(const std::filesystem::path& path, eastl::vector<std::byte>& data, size_t limit) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnReadText)(const std::filesystem::path& path, std::string& text, size_t limit) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnReadEASTLText)(const std::filesystem::path& path, eastl::string& text, size_t limit) = nullptr;
        Pitaya::IO::FileResult (ENGINE_CALL *OnWriteBinary)(const std::filesystem::path& path, std::span<const std::byte> data, Pitaya::IO::FileWriteMode mode) = nullptr;
    };
}

namespace Pitaya::IO
{
    // Main-thread view, valid until the next FileSystem synchronization.
    inline std::span<const FileChange> GetFileChanges()
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnGetFileChanges();
    }
    inline const std::filesystem::path& GetRoot(Directory directory)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnGetRoot(directory);
    }
    inline std::filesystem::path GetNativePath(const std::filesystem::path& path, FileAccess access = FileAccess::Read)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnGetNativePath(path, access);
    }
    inline std::filesystem::path ResolvePath(const std::filesystem::path& path, FileAccess access = FileAccess::Read)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnResolvePath(path, access);
    }
    template<Pitaya::Core::StringViewType View>
    inline std::filesystem::path ResolvePath(View path, FileAccess access = FileAccess::Read)
    {
        if (path.empty())
            return {};
        const auto text = std::u8string_view(reinterpret_cast<const char8_t*>(path.data()), path.size());
        return ResolvePath(std::filesystem::path(text), access);
    }
    inline bool TransformToVirtualPath(const std::filesystem::path& path, const std::filesystem::path& base, std::filesystem::path& result)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnTransformToVirtualPath(path, base, result);
    }

    inline bool Exists(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnExists(path);
    }
    inline bool IsFile(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnIsFile(path);
    }
    inline bool IsDirectory(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnIsDirectory(path);
    }
    inline FileResult GetFileSize(const std::filesystem::path& path, uintmax_t& size)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnGetFileSize(path, size);
    }
    inline FileResult GetLastWriteTime(const std::filesystem::path& path, std::filesystem::file_time_type& time)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnGetLastWriteTime(path, time);
    }
    inline FileResult CreateDirectories(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnCreateDirectories(path);
    }
    inline FileResult CopyFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace = false)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnCopyFileTo(source, target, replace);
    }
    inline FileResult MoveFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace = false)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnMoveFileTo(source, target, replace);
    }
    inline FileResult RemoveFile(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnRemoveFile(path);
    }
    template<typename Visitor>
    inline FileResult EnumerateDirectory(const std::filesystem::path& path, bool recursive, Visitor&& visit, std::filesystem::directory_options options = std::filesystem::directory_options::skip_permission_denied)
    {
        // Enumeration is synchronous, so the visitor can stay on the caller's stack.
        auto callback = [&](const std::filesystem::directory_entry& entry) { return visit(entry); };
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnEnumerateDirectory(
            path, recursive, options, &callback, [](void* context, const std::filesystem::directory_entry& entry) -> bool
            {
                return (*static_cast<decltype(callback)*>(context))(entry);
            });
    }

    inline FileResult OpenRead(const std::filesystem::path& path, std::ifstream& stream, bool atEnd = false)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnOpenRead(path, stream, atEnd);
    }
    inline FileResult OpenWrite(const std::filesystem::path& path, FileWriter& writer, FileWriteMode mode = FileWriteMode::Replace)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnOpenWrite(path, writer, mode);
    }
    inline FileResult ReadBinary(const std::filesystem::path& path, eastl::vector<std::byte>& data, size_t limit = SIZE_MAX)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnReadBinary(path, data, limit);
    }
    template<Pitaya::Core::StringType String>
    inline FileResult ReadText(const std::filesystem::path& path, String& text, size_t limit = SIZE_MAX)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnReadText(path, text, limit);
    }
    inline FileResult WriteBinary(const std::filesystem::path& path, std::span<const std::byte> data, FileWriteMode mode = FileWriteMode::Replace)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::IO::FileSystem>().InvokeOnWriteBinary(path, data, mode);
    }
    inline FileResult WriteText(const std::filesystem::path& path, std::string_view text, FileWriteMode mode = FileWriteMode::Replace)
    {
        return WriteBinary(path, std::as_bytes(std::span(text)), mode);
    }
    inline FileResult WriteText(const std::filesystem::path& path, const Pitaya::Core::EASTLStringOrView auto& text, FileWriteMode mode = FileWriteMode::Replace)
    {
        return WriteText(path, std::string_view(text.data(), text.size()), mode);
    }
}
