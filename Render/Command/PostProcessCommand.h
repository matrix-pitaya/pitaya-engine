#pragma once

#include<Core/Math/Rect.h>
#include<Core/Container/SlotMap.h>
#include<Render/Common/RenderCommandType.h>
#include<Render/Common/PostProcessStep.h>
#include<Graphic/Common/GraphicResource.h>

namespace Pitaya::Render
{
    struct PostProcessCommand
    {
        inline static constexpr const RenderCommandType Type = RenderCommandType::PostProcess;
        Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle WriteFrameBufferHandle;  // Destination framebuffer for this step.
        Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle ReadFrameBufferHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle ProcessShaderHandle;
        Pitaya::Render::PostProcessStep PostProcessStep;

        // MSAA resolve parameters
        bool ResolveMSAA = false;
        glm::uvec2 ResolveSize = { 0,0 };
        Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle ResolveFrameBufferHandle;   //From MSAA Framebuffer Resolve To Normal Internal Framebuffer
    };
}