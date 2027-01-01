#pragma once

#include<IO/Common/FileType.h>
#include<cstdio>
#include<utility>

#if defined(PITAYA_PLATFORM_WINDOWS)
#include<Core/Utils/System.h>
#endif

namespace Pitaya::IO
{
    // Closing without Commit discards an unpublished replacement. Append writes directly.
    class FileWriter
    {
        friend class FileSystem;
    public:
        FileWriter() = default;
        ~FileWriter() noexcept
        {
            if (stream || !temporary.empty())
                Discard();
        }

    public:
        FileWriter(const FileWriter&) = delete;
        FileWriter& operator=(const FileWriter&) = delete;
        FileWriter(FileWriter&&) = delete;
        FileWriter& operator=(FileWriter&&) = delete;

    public:
        inline bool Write(const void* data, size_t size)
        {
            return stream && (!size || std::fwrite(data, 1, size, stream) == size);
        }
        inline FileResult Commit()
        {
            if (!stream)
                return FileResult::Invalid;

            const bool failed = std::ferror(stream) != 0;
            if (std::fclose(std::exchange(stream, nullptr)) != 0 || failed)
                return FileResult::WriteFailed;
            if (mode == FileWriteMode::Append)
                return FileResult::Success;

            const auto result = MoveNativeFile(temporary, target, mode == FileWriteMode::Replace);
            if (result == FileResult::Success)
                temporary.clear();
            return result;
        }

    private:
        inline void Discard() noexcept
        {
            if (stream)
                std::fclose(stream);
            if (!temporary.empty())
            {
                std::error_code error;
                std::filesystem::remove(temporary, error);
            }
        }

    private:
        static inline FileResult MoveNativeFile(const std::filesystem::path& source, const std::filesystem::path& target, bool replace)
        {
#if defined(PITAYA_PLATFORM_WINDOWS)
            if (::MoveFileExW(source.c_str(), target.c_str(), replace ? MOVEFILE_REPLACE_EXISTING : 0))
                return FileResult::Success;
            return TranslateFileError(std::error_code(static_cast<int>(::GetLastError()), std::system_category()));
#else
            std::error_code error;
            if (replace)
            {
                std::filesystem::rename(source, target, error);
            }
            else
            {
                // Publish without overwriting a winner between an existence check and a rename.
                std::filesystem::create_hard_link(source, target, error);
                if (!error)
                    std::filesystem::remove(source, error);
            }
            return TranslateFileError(error);
#endif
        }

    private:
        std::filesystem::path target;
        std::filesystem::path temporary;
        std::FILE* stream = nullptr;
        FileWriteMode mode = FileWriteMode::Invalid;
    };
}
