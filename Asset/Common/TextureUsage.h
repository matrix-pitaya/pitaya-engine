#pragma once

#include<Graphic/Common/PixelFormat.h>
#include<cstdint>

namespace Pitaya::Asset
{
	// Texture usage determines the pixel format and color space for GPU uploads.
	enum class TextureUsage : uint32_t
	{
		Color,		// sRGB 8-bit   → SRGB8_A8      (color textures such as albedo, emission and UI)
		Linear,		// Linear 8-bit → RGBA8         (data textures such as metallic, roughness, AO, normals and masks)
		HDR,		// 16-bit float → RGBA16F       (HDR equirect / LUT)

		Invalid
	};

	inline Pitaya::Graphic::PixelFormat TextureUsageToPixelFormat(TextureUsage usage) noexcept
	{
		switch (usage)
		{
			case TextureUsage::Color:	return Pitaya::Graphic::PixelFormat::SRGB8_A8;
			case TextureUsage::Linear:	return Pitaya::Graphic::PixelFormat::RGBA8;
			case TextureUsage::HDR:		return Pitaya::Graphic::PixelFormat::RGBA16F;
			case TextureUsage::Invalid:	return Pitaya::Graphic::PixelFormat::Invalid;
			default:					return Pitaya::Graphic::PixelFormat::Invalid;
		}
	}
}
