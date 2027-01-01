#pragma once

#include<cwctype>
#include<filesystem>
#include<string>
#include<system_error>

namespace Pitaya::Core
{
	inline std::string ToUTF8(const std::filesystem::path& path)
	{
		const auto text = path.u8string();
		return std::string(reinterpret_cast<const char*>(text.data()), text.size());
	}
	inline std::filesystem::path NormalizePath(const std::filesystem::path& path)
	{
		if (path.empty() || path.native().find(std::filesystem::path::value_type{}) != std::filesystem::path::string_type::npos)
			return {};

		std::error_code error;
		const auto absolute = std::filesystem::absolute(path, error);
		if (error)
			return {};

		auto result = std::filesystem::weakly_canonical(absolute, error);
		if (error)
			return {};
		if (!result.has_filename() && result != result.root_path())
			result = result.parent_path();
		return result;
	}
	inline std::filesystem::path PathKey(const std::filesystem::path& path)
	{
		auto key = path.lexically_normal();
#if defined(PITAYA_PLATFORM_WINDOWS)
		auto text = key.native();
		for (auto& c : text)
			c = static_cast<wchar_t>(std::towlower(c));
		return text;
#else
		return key;
#endif
	}
	// Both inputs must already be normalized. IsSubPath handles arbitrary native paths.
	inline bool ContainsPath(const std::filesystem::path& root, const std::filesystem::path& path)
	{
		if (path.empty() || root.empty())
			return false;

		const auto relative = PathKey(path).lexically_relative(PathKey(root));
		return !relative.empty() && relative != "." && *relative.begin() != "..";
	}
	inline bool IsSubPath(const std::filesystem::path& path, const std::filesystem::path& root)
	{
		return ContainsPath(NormalizePath(root), NormalizePath(path));
	}
	inline std::filesystem::path ResolveRelativePath(const std::filesystem::path& root, const std::filesystem::path& base, const std::filesystem::path& relative)
	{
		if (relative.empty() || relative.has_root_path() || relative.native().find(':') != std::filesystem::path::string_type::npos)
			return {};

		const auto path = NormalizePath(base / relative);
		return ContainsPath(NormalizePath(root), path) ? path : std::filesystem::path{};
	}
}
