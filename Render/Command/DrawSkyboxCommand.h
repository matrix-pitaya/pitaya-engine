#pragma once

#include<Core/Container/SlotMap.h>
#include<Render/Common/RenderCommandType.h>
#include<Graphic/Common/GraphicResource.h>

namespace Pitaya::Render
{
    struct DrawSkyboxCommand
    {
        inline static constexpr const RenderCommandType Type = RenderCommandType::DrawSkybox;
    };
}