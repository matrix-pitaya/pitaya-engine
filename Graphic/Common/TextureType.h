#pragma once

#include<Core/Utils/Type.h>
#include<eastl/string_view.h>
#include<cstdint>

namespace Pitaya::Graphic
{
	enum class TextureType : uint32_t
	{
		Texture2D = 0,
		Texture3D,
		TextureCubemap,
		Texture2DArray,

		Unknown
	};

	inline constexpr const char* GetTextureTypeName(TextureType type) noexcept
	{
		switch (type)
		{
			case Pitaya::Graphic::TextureType::Texture2D:		return "Texture2D";
			case Pitaya::Graphic::TextureType::Texture2DArray:	return "Texture2DArray";
			case Pitaya::Graphic::TextureType::Texture3D:		return "Texture3D";
			case Pitaya::Graphic::TextureType::TextureCubemap:	return "TextureCubemap";
			case Pitaya::Graphic::TextureType::Unknown:			return "Unknown";
			default:											return "Unknown";
		}
	}

	template<Pitaya::Core::StringViewType StringView = eastl::string_view>
	inline constexpr StringView ToString(TextureType type) noexcept
	{
		return GetTextureTypeName(type);
	}
}
