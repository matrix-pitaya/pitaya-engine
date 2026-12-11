#pragma once

#include<Core/Container/SlotMap.h>
#include<Graphic/Common/GraphicResource.h>

namespace Pitaya::Render
{
    struct BRDFLUTBakeInput
    {
        Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle Output;
        uint32_t Resolution = 128;
    };
}
