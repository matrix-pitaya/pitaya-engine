#pragma once

#include<Core/PassKey/PassKey.h>
#include<Core/Container/SlotMap.h>
#include<Graphic/Frontend/Buffer/VertexBuffer.h>
#include<Graphic/Frontend/Buffer/IndexBuffer.h>
#include<vector>

namespace Pitaya::Graphic
{
    class GraphicsDevice;
    struct VertexArray
    {
        struct Factory
        {
            friend class GraphicsDevice;
        private:
            static VertexArray Create();
            static void Destroy(VertexArray);
        };
        struct Operate
        {
            friend class GraphicsDevice;
        private:
            static void Link(VertexArray, VertexBuffer, IndexBuffer);
        };

        Pitaya::Graphic::Identifier<VertexArray> Id = 0;
        Pitaya::Core::SlotMap<VertexBuffer>::Handle VertexBufferHandle;
        Pitaya::Core::SlotMap<IndexBuffer>::Handle IndexBufferHandle;
    };
}
