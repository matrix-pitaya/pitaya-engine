#pragma once

#include<Core/Container/SlotMap.h>
#include<Render/Common/RenderCommandType.h>
#include<Graphic/Common/GraphicResource.h>

namespace Pitaya::Render
{
    struct InstancedDrawCommand
    {
        inline static constexpr const RenderCommandType Type = RenderCommandType::InstanceDraw;

        Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle VertexArrayHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle ShaderHandle;

        // Render state
        bool DepthTest = true;
        bool Blend = false;
        bool CullFace = true;

        // Indexed draw parameters
        uint32_t IndexCount = 0;
        uint32_t BaseIndex = 0;
        uint32_t BaseVertex = 0;

        // Material ID
        uint32_t MaterialId = 0;

        // Instance range
        uint32_t InstanceCount = 0;  // Number of instances in this draw.
        uint32_t BaseInstance = 0;   // Index of the first instance in the SSBO.
    };
}
