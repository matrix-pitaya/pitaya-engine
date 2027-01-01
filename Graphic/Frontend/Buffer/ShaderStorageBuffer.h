#pragma once

#include<Graphic/Common/Identifier.h>
#include<cstdint>

namespace Pitaya::Graphic
{
    class GraphicsDevice;
    struct ShaderStorageBuffer
    {
        struct Factory
        {
            friend class GraphicsDevice;
        private:
            static ShaderStorageBuffer Create(uint32_t size, uint32_t bindingPoint);
            static void Destroy(ShaderStorageBuffer);
        };

        Pitaya::Graphic::Identifier<ShaderStorageBuffer> Id = 0;
        uint32_t size = 0;
        uint32_t bindingPoint = 0;
    };
}
