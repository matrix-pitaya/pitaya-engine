#pragma once

#include<Core/Utils/Type.h>

#include<eastl/string_view.h>
#include<algorithm>
#include<cctype>
#include<cstddef>
#include<cstring>
#include<type_traits>

namespace Pitaya::Core
{
	template<StringViewType View = eastl::string_view, StringSource Input>
	inline constexpr View ToStringView(const Input& value) noexcept
	{
		if constexpr (StringType<Input> || StringViewType<Input>)
		{
			return value.empty() ? View{} : View(value.data(), value.size());
		}
		else if constexpr (std::is_bounded_array_v<Input>)
		{
			const auto* end = std::find(value, value + std::extent_v<Input>, '\0');
			return View(value, static_cast<size_t>(end - value));
		}
		else
		{
			const char* text = value;
			return text ? View(text) : View{};
		}
	}
	template<StringViewType View = eastl::string_view, StringType String>
	View ToStringView(const String&&) = delete;

	template<StringType String>
	inline void TransformCase(String& value, int (*convert)(int)) noexcept
	{
		std::transform(value.begin(), value.end(), value.begin(),
			[convert](unsigned char c) { return static_cast<char>(convert(c)); });
	}
	template<StringType String, StringSource Input>
	inline String TransformCaseCopy(const Input& value, int (*convert)(int))
	{
		const auto view = ToStringView(value);
		if (view.empty()) { return {}; }

		String result(view.data(), view.size());
		TransformCase(result, convert);
		return result;
	}

	// An explicit result type always requests a copy, even for a mutable string.
	template<typename Result = void, StringType String>
		requires std::same_as<Result, void>
	inline void ToLower(String& str) noexcept
	{
		TransformCase(str, std::tolower);
	}
	template<typename Result = void, StringType String>
		requires std::same_as<Result, void>
	inline void ToUpper(String& str) noexcept
	{
		TransformCase(str, std::toupper);
	}

	template<StringType String = eastl::string, StringSource Input>
	inline String ToLower(const Input& value)
	{
		return TransformCaseCopy<String>(value, std::tolower);
	}
	template<StringType String = eastl::string, StringSource Input>
	inline String ToUpper(const Input& value)
	{
		return TransformCaseCopy<String>(value, std::toupper);
	}

	template <size_t N>
	inline void ToUpper(char(&arr)[N]) noexcept
	{
		for (size_t i = 0; i < N; ++i)
		{
			if (arr[i] == '\0') { break; }
			arr[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(arr[i])));
		}
	}
	template <size_t N>
	inline void ToLower(char(&arr)[N]) noexcept
	{
		for (size_t i = 0; i < N; ++i)
		{
			if (arr[i] == '\0') { break; }
			arr[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(arr[i])));
		}
	}

	inline void CopyStringToBuffer(const StringSource auto& value, char* buffer, size_t size) noexcept
	{
		if (buffer == nullptr || size == 0) { return; }
		const auto view = ToStringView(value);
		const size_t copyLength = std::min<size_t>(view.size(), size - 1);
		if (copyLength != 0) { std::memmove(buffer, view.data(), copyLength); }
		buffer[copyLength] = '\0';
	}
	template <size_t N>
	inline void CopyStringToCharArray(const StringSource auto& value, char(&arr)[N]) noexcept
	{
		CopyStringToBuffer(value, arr, N);
	}
}
