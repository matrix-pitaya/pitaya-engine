#pragma once

#include<filesystem>
#include<string>

#if defined(PITAYA_PLATFORM_WINDOWS)
#include<Core/Utils/System.h>
#include<shellapi.h>
#include<stdlib.h>
#pragma comment(lib, "Shell32.lib")
#endif

namespace Pitaya::Core
{
	inline const std::filesystem::path& GetExecutableDirectory()
	{
		static const std::filesystem::path directory = []() -> std::filesystem::path
		{
#if defined(PITAYA_PLATFORM_WINDOWS)
			std::wstring path(MAX_PATH, L'\0');
			for (;;)
			{
				const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
				if (!length) { return {}; }
				if (length < path.size())
				{
					path.resize(length);
					return std::filesystem::path(path).parent_path();
				}
				path.resize(path.size() * 2);
			}
#else
			return std::filesystem::current_path();
#endif
		}();
		return directory;
	}
	inline const std::filesystem::path& GetWorkspace()
	{
		static const std::filesystem::path workspace = []() -> std::filesystem::path
		{
#if defined(PITAYA_PLATFORM_WINDOWS)
			if (__argc > 1)
			{
				int count = 0;
				auto** args = CommandLineToArgvW(GetCommandLineW(), &count);
				if (!args) { return {}; }
				const std::filesystem::path marker = count > 1 ? args[1] : L"";
				LocalFree(args);
				if (!marker.empty()) { return std::filesystem::absolute(marker).parent_path(); }
			}
#endif
			return GetExecutableDirectory() / "workspace";
		}();
		return workspace;
	}
}
