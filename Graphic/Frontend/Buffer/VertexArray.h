#pragma once

#include<Core/PassKey/PassKey.h>
#include<Core/Container/SlotMap.h>
#include<Graphic/Frontend/Buffer/VertexBuffer.h>
#include<Graphic/Frontend/Buffer/IndexBuffer.h>
#include<vector>

namespace Pitaya::Graphic
{
    class RHIDevice;
    struct VertexArray
    {
        struct Factory
        {
            friend class RHIDevice;
        private:
            static VertexArray Create();
            static void Destroy(VertexArray);
        };
        struct Operate
        {
            friend class RHIDevice;
        private:
            static void Link(VertexArray, VertexBuffer, IndexBuffer);
        };

        Pitaya::Graphic::Identifier<VertexArray> Id = 0;
        Pitaya::Core::SlotMap<VertexBuffer>::Handle VertexBufferHandle;
        Pitaya::Core::SlotMap<IndexBuffer>::Handle IndexBufferHandle;
    };
}
