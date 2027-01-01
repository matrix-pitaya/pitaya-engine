#pragma once

#include<Graphic/Frontend/Shader/Shader.h>

#include<string>

namespace Pitaya::Graphic
{
    struct BufferElement
    {
        BufferElement() = default;
        BufferElement(Pitaya::Graphic::ShaderVariableType type, uint32_t Location, bool normalized = false, bool instanced = false)
            : Type(type), Location(Location), Size(Pitaya::Graphic::GetShaderVariableTypeSize(type)), Offset(0), Normalized(normalized), Instanced(instanced){ }

        // Number of components per vector or matrix column.
        inline uint32_t GetComponentCount() const noexcept
        {
            switch (Type)
            {
                case Pitaya::Graphic::ShaderVariableType::Float:   return 1;
                case Pitaya::Graphic::ShaderVariableType::Float2:  return 2;
                case Pitaya::Graphic::ShaderVariableType::Float3:  return 3;
                case Pitaya::Graphic::ShaderVariableType::Float4:  return 4;
                case Pitaya::Graphic::ShaderVariableType::Mat3:    return 3;
                case Pitaya::Graphic::ShaderVariableType::Mat4:    return 4;
                case Pitaya::Graphic::ShaderVariableType::Int:     return 1;
                case Pitaya::Graphic::ShaderVariableType::Int2:    return 2;
                case Pitaya::Graphic::ShaderVariableType::Int3:    return 3;
                case Pitaya::Graphic::ShaderVariableType::Int4:    return 4;
                case Pitaya::Graphic::ShaderVariableType::Bool:    return 1;
                case Pitaya::Graphic::ShaderVariableType::Invalid: return 0;
                default:                                           return 0;
            }
        }

    public:
        uint32_t Size = 0;
        uint32_t Offset = 0;
        uint32_t Location = 0;
        bool Normalized = false;
        bool Instanced = false;
        Pitaya::Graphic::ShaderVariableType Type = Pitaya::Graphic::ShaderVariableType::Invalid;
    };
}
