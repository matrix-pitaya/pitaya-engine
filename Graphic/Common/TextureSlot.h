#pragma once

#include<cstdint>

namespace Pitaya::Graphic
{
	enum class TextureSlot : uint8_t
	{
		Albedo = 0,       // Base color
		Specular,         // Specular reflection
		Normal,           // Surface normal
		Metallic,         // Metalness
		Roughness,        // Surface roughness
		AmbientOcclusion, // Ambient occlusion
		Emission,         // Emissive color
		Height,           // Height or displacement
		Mask,             // Mask

		CSM,
		SPOT,
		POINT
	};

	inline constexpr const size_t MaterialTextureSlotCount = static_cast<size_t>(TextureSlot::Mask) + 1;
	inline constexpr const size_t ShadowTextureSlotCount = static_cast<size_t>(TextureSlot::POINT) - static_cast<size_t>(TextureSlot::CSM) + 1;
}
