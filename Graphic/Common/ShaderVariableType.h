#pragma once

#include<cstdint>

namespace Pitaya::Graphic
{
	enum class ShaderVariableType : uint32_t
	{
		Float = 0,
		Float2,
		Float3,
		Float4,
		Mat3,
		Mat4,
		Int,
		Int2,
		Int3,
		Int4,
		Bool,

		Invalid
	};

    inline uint32_t GetShaderVariableTypeSize(ShaderVariableType type) noexcept
    {
        switch (type)
        {
            case Pitaya::Graphic::ShaderVariableType::Float:    return 4;
            case Pitaya::Graphic::ShaderVariableType::Float2:   return 4 * 2;
            case Pitaya::Graphic::ShaderVariableType::Float3:   return 4 * 3;
            case Pitaya::Graphic::ShaderVariableType::Float4:   return 4 * 4;
            case Pitaya::Graphic::ShaderVariableType::Mat3:     return 4 * 3 * 3;
            case Pitaya::Graphic::ShaderVariableType::Mat4:     return 4 * 4 * 4;
            case Pitaya::Graphic::ShaderVariableType::Int:      return 4;
            case Pitaya::Graphic::ShaderVariableType::Int2:     return 4 * 2;
            case Pitaya::Graphic::ShaderVariableType::Int3:     return 4 * 3;
            case Pitaya::Graphic::ShaderVariableType::Int4:     return 4 * 4;
            case Pitaya::Graphic::ShaderVariableType::Bool:     return 1;
            case Pitaya::Graphic::ShaderVariableType::Invalid:  return 0;
            default:										return 0;
        }
    }
}
