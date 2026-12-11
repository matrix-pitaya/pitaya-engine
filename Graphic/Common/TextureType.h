#pragma once

#include<Core/Utils/String.h>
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

	inline std::string_view ToString(Pitaya::Graphic::TextureType type)
	{
		switch (type)
		{
			case Pitaya::Graphic::TextureType::Texture2D:		return "Texture2D";
			case Pitaya::Graphic::TextureType::Texture2DArray:	return "Texture2DArray";
			case Pitaya::Graphic::TextureType::Texture3D:		return "Texture3D";
			case Pitaya::Graphic::TextureType::TextureCubemap:	return "TextureCubemap";
			case Pitaya::Graphic::TextureType::Unknown:			return "Unknown";
			default:										return "Unknown";
		}
	}
}
