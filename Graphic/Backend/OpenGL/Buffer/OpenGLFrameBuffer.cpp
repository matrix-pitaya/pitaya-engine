#include<Graphic/Frontend/Buffer/FrameBuffer.h>
#include<string>
#include<exception>
#include<stdexcept>

#if defined(PITAYA_GRAPHICS_OPENGL)
#include<Graphic/Backend/OpenGL/PixelFormatGL.h>

Pitaya::Graphic::FrameBuffer Pitaya::Graphic::FrameBuffer::Factory::Create()
{
    GLuint fboId = 0;
    glGenFramebuffers(1, &fboId);
    return { fboId, 0, 0, 0, 0, { } };
}
Pitaya::Graphic::FrameBuffer Pitaya::Graphic::FrameBuffer::Factory::Create(Pitaya::Graphic::FrameBufferSpecification specification)
{
    // With MSAA, the main FBO uses multisampled attachments.
    // Otherwise, it uses single-sample attachments.
    GLuint FBO = 0;
    GLuint colorAttachment = 0;
    GLuint depthAttachment = 0;

    // Only MSAA needs a single-sample FBO for the resolved image.
    GLuint intermediateFBO = 0;
    GLuint intermediateColorAttachment = 0;

    const bool multisample = specification.Samples > 1;
    const auto colorTriplet = Pitaya::Graphic::PixelFormatToGL(specification.ColorFormat);

    // Create the main framebuffer.
    glGenFramebuffers(1, &FBO);
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);

    // Create the color attachment.
    glGenTextures(1, &colorAttachment);
    if (multisample)
    {
        glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, colorAttachment);
        glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, specification.Samples, colorTriplet.InternalFormat, specification.Width, specification.Height, GL_TRUE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE, colorAttachment, 0);
    }
    else
    {
        glBindTexture(GL_TEXTURE_2D, colorAttachment);
        glTexImage2D(GL_TEXTURE_2D, 0, colorTriplet.InternalFormat, specification.Width, specification.Height, 0, colorTriplet.Format, colorTriplet.Type, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorAttachment, 0);
    }

    // Create a depth attachment unless DepthFormat is Invalid.
    if (specification.DepthFormat != Pitaya::Graphic::PixelFormat::Invalid)
    {
        const auto depthTriplet = Pitaya::Graphic::PixelFormatToGL(specification.DepthFormat);
        const GLenum depthAttachmentPoint = Pitaya::Graphic::DepthFormatToAttachment(specification.DepthFormat);

        glGenTextures(1, &depthAttachment);
        if (multisample)
        {
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, depthAttachment);
            glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, specification.Samples, depthTriplet.InternalFormat, specification.Width, specification.Height, GL_TRUE);
            glFramebufferTexture2D(GL_FRAMEBUFFER, depthAttachmentPoint, GL_TEXTURE_2D_MULTISAMPLE, depthAttachment, 0);
        }
        else
        {
            glBindTexture(GL_TEXTURE_2D, depthAttachment);
            glTexImage2D(GL_TEXTURE_2D, 0, depthTriplet.InternalFormat, specification.Width, specification.Height, 0, depthTriplet.Format, depthTriplet.Type, nullptr);
            glFramebufferTexture2D(GL_FRAMEBUFFER, depthAttachmentPoint, GL_TEXTURE_2D, depthAttachment, 0);
        }
    }

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        Pitaya::Graphic::FrameBuffer::Factory::Destroy({ FBO, intermediateFBO, colorAttachment, intermediateColorAttachment, depthAttachment, specification });
        throw std::runtime_error("Framebuffer Is Not Complete!");
    }

    // Create an intermediate framebuffer for the MSAA resolve.
    if (multisample)
    {
        glGenFramebuffers(1, &intermediateFBO);
        glBindFramebuffer(GL_FRAMEBUFFER, intermediateFBO);

        glGenTextures(1, &intermediateColorAttachment);
        glBindTexture(GL_TEXTURE_2D, intermediateColorAttachment);

        // Match the resolve texture to the color format of the main framebuffer.
        glTexImage2D(GL_TEXTURE_2D, 0, colorTriplet.InternalFormat, specification.Width, specification.Height, 0, colorTriplet.Format, colorTriplet.Type, nullptr);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, intermediateColorAttachment, 0);

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        {
            Pitaya::Graphic::FrameBuffer::Factory::Destroy({ FBO, intermediateFBO, colorAttachment, intermediateColorAttachment, depthAttachment, specification });
            throw std::runtime_error("Intermediate Framebuffer Is Not Complete!");
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return { FBO, intermediateFBO, colorAttachment, intermediateColorAttachment, depthAttachment, specification };
}
void Pitaya::Graphic::FrameBuffer::Factory::Destroy(Pitaya::Graphic::FrameBuffer frameBuffer)
{ 
    // With MSAA, the main FBO uses multisampled attachments.
    // Otherwise, it uses single-sample attachments.
    GLuint FBO = frameBuffer.Id;
    GLuint colorAttachment = frameBuffer.ColorAttachmentId;
    GLuint depthAttachment = frameBuffer.DepthAttachmentId;

    // Only MSAA needs a single-sample FBO for the resolved image.
    GLuint intermediateFBO = frameBuffer.InternalId;
    GLuint intermediateColorAttachment = frameBuffer.InternalColorAttachmentId;

    if (FBO) { glDeleteFramebuffers(1, &FBO); }
    if (colorAttachment) { glDeleteTextures(1, &colorAttachment); }
    if (depthAttachment) { glDeleteTextures(1, &depthAttachment); }

    // Release the intermediate framebuffer and its color attachment.
    if (intermediateFBO) { glDeleteFramebuffers(1, &intermediateFBO); }
    if (intermediateColorAttachment) { glDeleteTextures(1, &intermediateColorAttachment); }
}
#endif