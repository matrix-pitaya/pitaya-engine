#pragma once

#include<Core/Utils/String.h>
#include<Core/Utils/Type.h>
#include<eastl/functional.h>
#include<array>
#include<bit>
#include<cstddef>
#include<cstdint>
#include<functional>

#if defined(PITAYA_PLATFORM_WINDOWS)
#include<objbase.h>
#endif

namespace Pitaya::Core
{
	struct GUID
	{
		constexpr GUID() = default;
		constexpr GUID(const StringSource auto& source)
			: GUID(Parse(ToStringView(source))) {}
		explicit constexpr GUID(const std::array<uint64_t, 2>& words) noexcept
			: value(words), text(Format(words)) {}

		constexpr bool operator==(const GUID& other) const noexcept
		{ 
			return value[1] == other.value[1] && value[0] == other.value[0];
		}
		constexpr bool operator!=(const GUID& other) const noexcept
		{ 
			return !(*this == other);
		}
		constexpr bool operator<(const GUID& other) const noexcept
		{
			return value[1] < other.value[1] || (value[1] == other.value[1] && value[0] < other.value[0]);
		}

		explicit constexpr operator bool() const noexcept
		{
			return value[1] != 0 || value[0] != 0;
		}
		constexpr const uint64_t& operator[](size_t index) const noexcept
		{
			return value[index == 0 ? 0 : 1];
		}

		constexpr uint64_t at(size_t index) const noexcept
		{
			return (*this)[index];
		}
		// Persist only the 128-bit value. The text is derived from it.
		constexpr const std::array<uint64_t, 2>& GetWords() const noexcept
		{
			return value;
		}

		// The view borrows this GUID's null-terminated text.
		template<StringViewType View = eastl::string_view>
		constexpr View ToString() const & noexcept
		{
			return View(text.data(), text.size() - 1);
		}
		template<StringViewType View = eastl::string_view>
		View ToString() const && = delete;

		template<StringType String>
		inline String ToString() const
		{
			return String(text.data(), text.size() - 1);
		}

	public:
		inline static GUID New()
		{
#if defined(PITAYA_PLATFORM_WINDOWS)
			::_GUID winGuid;
			if (::CoCreateGuid(&winGuid) == S_OK)
				return GUID(std::bit_cast<std::array<uint64_t, 2>>(winGuid));
#endif
			return {};
		}

	private:
		static constexpr uint64_t HexDigit(char c) noexcept
		{
			if (c >= '0' && c <= '9') { return c - '0'; }
			if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
			if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
			return 0;
		}
		static constexpr std::array<uint64_t, 2> Parse(eastl::string_view source) noexcept
		{
			size_t index = 0;
			std::array<uint64_t, 2> words = {};
			for (size_t i = 0; i + 1 < source.size() && index < 16; ++i)
			{
				if (source[i] == '-')
					continue;

				const auto byte = (HexDigit(source[i]) << 4) | HexDigit(source[i + 1]);
				words[index / 8] |= byte << ((index % 8) * 8);
				++index;
				++i;
			}
			return words;
		}
		static constexpr std::array<char, 37> Format(const std::array<uint64_t, 2>& words) noexcept
		{
			constexpr char digits[] = "0123456789abcdef";
			std::array<char, 37> result = {};
			size_t offset = 0;
			for (size_t i = 0; i < 16; ++i)
			{
				if (i == 4 || i == 6 || i == 8 || i == 10)
					result[offset++] = '-';

				const auto byte = static_cast<uint8_t>(words[i / 8] >> ((i % 8) * 8));
				result[offset++] = digits[byte >> 4];
				result[offset++] = digits[byte & 0x0f];
			}
			return result;
		}

	private:
		std::array<uint64_t, 2> value = {};
		std::array<char, 37> text = std::to_array("00000000-0000-0000-0000-000000000000");
	};
}

namespace std
{
	template<> 
	struct hash<Pitaya::Core::GUID>
	{
		size_t operator()(const Pitaya::Core::GUID& guid) const noexcept
		{
			const auto h1 = static_cast<size_t>(guid[1]);
			const auto h2 = static_cast<size_t>(guid[0]);
			return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
		}
	};
}

namespace eastl
{
	template<>
	struct hash<Pitaya::Core::GUID> : std::hash<Pitaya::Core::GUID> {};
}
