#pragma once

#include<Core/Utils/Type.h>
#include<cstdint>
#include<eastl/string_view.h>

namespace Pitaya::Import
{
	enum class TextureAPI : uint8_t
	{
		StbImage = 0,

		Invalid
	};

	inline constexpr const size_t TextureAPICount = static_cast<size_t>(TextureAPI::Invalid);
	inline constexpr const char* GetTextureAPIName(TextureAPI api) noexcept
	{
		switch (api)
		{
			case TextureAPI::StbImage:	return "StbImage";
			case TextureAPI::Invalid:	return "Invalid";
			default:					return "Invalid";
		}
	}

	template<Pitaya::Core::StringViewType StringView = eastl::string_view>
	inline constexpr StringView ToString(TextureAPI api) noexcept
	{
		return GetTextureAPIName(api);
	}
}
