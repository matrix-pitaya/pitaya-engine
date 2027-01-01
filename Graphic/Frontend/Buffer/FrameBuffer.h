#pragma once

#include<Graphic/Common/Identifier.h>
#include<Graphic/Common/FrameBufferSpecification.h>

namespace Pitaya::Graphic
{
    class GraphicsDevice;
    struct FrameBuffer
    {
        struct Factory
        {
            friend class GraphicsDevice;
        private:
            static FrameBuffer Create();
            static FrameBuffer Create(Pitaya::Graphic::FrameBufferSpecification spec);
            static void Destroy(FrameBuffer);
        };

        Pitaya::Graphic::Identifier<FrameBuffer> Id = 0;
        Pitaya::Graphic::Identifier<FrameBuffer> InternalId = 0;
        Pitaya::Graphic::Identifier<Texture2D> ColorAttachmentId = 0;
        Pitaya::Graphic::Identifier<Texture2D> InternalColorAttachmentId = 0;
        Pitaya::Graphic::Identifier<Texture2D> DepthAttachmentId = 0;
        Pitaya::Graphic::FrameBufferSpecification Specification;
    };
}
