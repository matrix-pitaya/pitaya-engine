#pragma once

#include<Core/Container/SlotMap.h>
#include<Graphic/Common/GraphicResource.h>

namespace Pitaya::Render
{
    struct IBLBakeInput
    {
        Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle Equirect;
        Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle EnvCubemap;
        Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle Irradiance;
        Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle Prefiltered;
    };
}