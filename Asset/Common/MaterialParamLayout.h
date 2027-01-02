#pragma once

#include<Core/Identifier/GUID.h>
#include<eastl/string.h>
#include<eastl/vector.h>
#include<glm.hpp>
#include<cstdint>

namespace Pitaya::Asset
{
	enum class ParamType : uint8_t
	{
		Vector,
		Float,
		Texture,

		Invalid
	};

	struct ParamSlot
	{
		eastl::string Name;
		ParamType Type = ParamType::Invalid;
		uint32_t Index = 0;
		uint32_t Offset = 0;
		uint32_t Size = 0;
		glm::vec4 DefaultValue{ 0.0f };
		Pitaya::Core::GUID DefaultTexture;
		bool IsColor = false;
		bool HasRange = false;
		float Min = 0.0f;
		float Max = 1.0f;
	};

	struct MaterialParamLayout
	{
		eastl::vector<ParamSlot> Slots;
		uint32_t VectorCount = 0;
		uint32_t FloatCount = 0;
		uint32_t TextureCount = 0;
		uint32_t TotalBytes = 0;
		eastl::string Name;
		bool IsStandard = false;

		inline const ParamSlot* FindSlot(eastl::string_view name, ParamType type) const noexcept
		{
			for (const auto& slot : Slots)
			{
				if (slot.Type == type && slot.Name == name)
					return &slot;
			}
			return nullptr;
		}
	};
}
