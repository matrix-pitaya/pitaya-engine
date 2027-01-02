#include<Render/Frontend/Renderer.h>
#include<Graphic/Common/BindPoint.h>
#include<Graphic/Frontend/Buffer/ShaderStorageBuffer.h>
#include<Graphic/Frontend/Buffer/UniformBuffer.h>
#include<Graphic/Frontend/Texture/Texture2D.h>
#include<Graphic/Frontend/Texture/Texture2DArray.h>
#include<Graphic/Frontend/Texture/TextureCubemap.h>
#include<Graphic/Common/TextureSlot.h>
#include<Log/Common/FuncTable.h>

#include<gtc/type_ptr.hpp>
#include<memory>
#include<stdexcept>
#include<string>

#if defined(PITAYA_GRAPHICS_OPENGL) && defined(PITAYA_WINDOW_GLFW)
#include<GL/glew.h>
#include<GLFW/glfw3.h>

namespace
{
    struct OpenGLGraphicsContext
    {
        GLFWwindow* Window = nullptr;
    };
}

bool Pitaya::Render::Renderer::InitializeRenderContext(void* nativeWindow)
{
    auto glfwWindow = reinterpret_cast<GLFWwindow*>(nativeWindow);
    PITAYA_CHECK(glfwWindow)

    // Bind the window's OpenGL context to the render thread.
    glfwMakeContextCurrent(glfwWindow);
    glfwSwapInterval(1);

    // Initialize GLEW after binding the context.
    PITAYA_CHECK(glewInit() == GLEW_OK)

    glEnable(GL_DEPTH_TEST);					// Enable depth testing.
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);						// Enable face culling.
    glCullFace(GL_BACK);						// Cull back faces.
    glEnable(GL_STENCIL_TEST);					// Enable stencil testing.
    glStencilFunc(GL_ALWAYS, 1, 0xFF);			// Always pass the stencil test.
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);	// Replace the stencil value only when both tests pass.
    glStencilMask(0xFF);						// Allow writes to all stencil bits.
    glEnable(GL_MULTISAMPLE);					// Enable multisample anti-aliasing.
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);		// Filter across cubemap face boundaries.
    //glEnable(GL_FRAMEBUFFER_SRGB);			// Post-processing handles gamma correction, so leave framebuffer sRGB conversion disabled.

    std::construct_at(&backendStorage.Cast<OpenGLGraphicsContext>(), OpenGLGraphicsContext{ glfwWindow });
    return true;
}
void Pitaya::Render::Renderer::ReleaseRenderContext()
{
    std::destroy_at(&backendStorage.Cast<OpenGLGraphicsContext>());
}

void Pitaya::Render::Renderer::NewRenderFrame()
{
    Pitaya::Graphic::ShaderStorageBuffer shaderStorageBuffer;

    // Grow the transform SSBO as needed and upload the instance transforms.
    size_t uploadTransformCount = renderPacket.GetReadBuffer().InstanceInfo.size();
    if (uploadTransformCount > 0)
    {
        PITAYA_CHECK(Pitaya::Graphic::GetShaderStorageBuffer(renderKit.InstanceModelTransformSSBO.Handle, shaderStorageBuffer))
        size_t requiredSize = uploadTransformCount * sizeof(InstanceInfo);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER,
            static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::InstanceModelTransform),
            shaderStorageBuffer.Id);

        // Check whether the existing allocation can hold all transforms for this frame.
        if (requiredSize > renderKit.InstanceModelTransformSSBO.Capacity)
        {
            // Reserve 50% more than the required size.
            renderKit.InstanceModelTransformSSBO.Capacity = requiredSize + (requiredSize / 2);
            glNamedBufferData(shaderStorageBuffer.Id, renderKit.InstanceModelTransformSSBO.Capacity, nullptr, GL_DYNAMIC_DRAW);	// Replace the GPU buffer storage.
        }

        // Upload the current frame's transforms.
        glNamedBufferSubData(shaderStorageBuffer.Id, 0, requiredSize, renderPacket.GetReadBuffer().InstanceInfo.data());
    }

    // Grow the bone SSBO as needed and upload the inverse bone matrices.
    size_t uploadBoneCount = renderPacket.GetReadBuffer().BoneMatrices.size();
    if (uploadBoneCount > 0)
    {
        PITAYA_CHECK(Pitaya::Graphic::GetShaderStorageBuffer(renderKit.BoneInverseMatriceSSBO.Handle, shaderStorageBuffer))
        size_t requiredBoneSize = uploadBoneCount * sizeof(glm::mat4);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER,
            static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::BoneInverseMatrice),
            shaderStorageBuffer.Id);

        if (requiredBoneSize > renderKit.BoneInverseMatriceSSBO.Capacity)
        {
            // Reserve 50% more than the required size.
            renderKit.BoneInverseMatriceSSBO.Capacity = requiredBoneSize + (requiredBoneSize / 2);
            glNamedBufferData(shaderStorageBuffer.Id, renderKit.BoneInverseMatriceSSBO.Capacity, nullptr, GL_DYNAMIC_DRAW);
        }

        glNamedBufferSubData(shaderStorageBuffer.Id, 0, requiredBoneSize, renderPacket.GetReadBuffer().BoneMatrices.data());
    }

    // Only the render thread resolves texture handles and writes resident material blocks.
    auto& materialSSBO = renderKit.MaterialSSBO;
    auto& uploads = resourceDispatcher.GetMaterialPool().GetUpdates();
    PITAYA_CHECK(Pitaya::Graphic::GetShaderStorageBuffer(materialSSBO.Handle, shaderStorageBuffer))
    constexpr auto materialBinding = static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::Material);

    size_t requiredCapacity = materialSSBO.Capacity;
    for (const auto& update : uploads.Updates)
        requiredCapacity = std::max(requiredCapacity, update.Offset + static_cast<size_t>(update.Size));

    if (requiredCapacity > materialSSBO.Capacity)
    {
        // Reallocating the original buffer would discard all the unchanged materials.
        const auto capacity = static_cast<uint32_t>(std::min<size_t>(UINT32_MAX, requiredCapacity + requiredCapacity / 2));
        const auto replacement = Pitaya::Graphic::CreateShaderStorageBuffer(capacity, materialBinding);
        Pitaya::Graphic::ShaderStorageBuffer buffer;
        PITAYA_CHECK(Pitaya::Graphic::GetShaderStorageBuffer(replacement, buffer))
        GLint64 allocated = 0;
        glGetNamedBufferParameteri64v(buffer.Id, GL_BUFFER_SIZE, &allocated);
        PITAYA_CHECK(allocated >= capacity)
        glCopyNamedBufferSubData(shaderStorageBuffer.Id, buffer.Id, 0, 0, materialSSBO.Capacity);
        resourceDispatcher.RetireMaterialBuffer(materialSSBO.Handle);
        materialSSBO.Handle = replacement;
        materialSSBO.Capacity = capacity;
        shaderStorageBuffer = buffer;
    }

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, materialBinding, shaderStorageBuffer.Id);
    const std::span<const uint32_t> offsets(uploads.TextureOffsets.data(), uploads.TextureOffsets.size());
    for (const auto& update : uploads.Updates)
    {
        auto* data = uploads.Data.data() + update.DataOffset;
        for (const auto offset : offsets.subspan(update.TextureStart, update.TextureCount))
        {
            Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle handle;
            static_assert(sizeof(handle) == sizeof(uint64_t));
            std::memcpy(&handle, data + offset, sizeof(handle));

            Pitaya::Graphic::Texture2D texture;
            if (!handle || !Pitaya::Graphic::GetTexture2D(handle, texture) || !texture.SamplerId)
            {
                PITAYA_CHECK(Pitaya::Graphic::GetTexture2D(renderKit.Fallback.TextureHandle, texture) && texture.SamplerId)
            }
            const uint64_t samplerId = texture.SamplerId;
            std::memcpy(data + offset, &samplerId, sizeof(samplerId));
        }
        glNamedBufferSubData(shaderStorageBuffer.Id, update.Offset, update.Size, data);
    }

    // Reserve space in the light SSBO here. BeginPass uploads the light data for each pass.
    size_t totalLightCount = renderPacket.GetReadBuffer().Lights.size();
    size_t headerSize = 4 * sizeof(uint32_t);
    size_t maxRequiredSize = headerSize + totalLightCount * sizeof(Pitaya::Render::LightInfo);
    PITAYA_CHECK(Pitaya::Graphic::GetShaderStorageBuffer(renderKit.SceneLightsSSBO.Handle, shaderStorageBuffer))
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER,
        static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::SceneLights),
        shaderStorageBuffer.Id);

    if (maxRequiredSize > renderKit.SceneLightsSSBO.Capacity)
    {
        renderKit.SceneLightsSSBO.Capacity = maxRequiredSize + (maxRequiredSize / 2);
        glNamedBufferData(shaderStorageBuffer.Id, renderKit.SceneLightsSSBO.Capacity, nullptr, GL_DYNAMIC_DRAW);
    }

    // Grow the shadow atlases to fit the required layers.
    auto EnsureAtlas = [this](RenderKit::ShadowAtlas& atlas, uint32_t requiredLayers, uint32_t resolution)
        {
            if (requiredLayers <= atlas.LayerCapacity)
                return;

            const auto newCapacity = std::max(4u, requiredLayers + requiredLayers / 2);
            const auto replacement = Pitaya::Graphic::CreateTexture2DArray(
                static_cast<int>(resolution), static_cast<int>(resolution),
                static_cast<int>(newCapacity), Pitaya::Graphic::PixelFormat::Depth32F);

            // Verify the new storage before releasing the atlas used by the previous frame.
            Pitaya::Graphic::Texture2DArray texture;
            PITAYA_CHECK(Pitaya::Graphic::GetTexture2DArray(replacement, texture))
            GLint layers = 0;
            glGetTextureLevelParameteriv(texture.Id, 0, GL_TEXTURE_DEPTH, &layers);
            PITAYA_CHECK(layers == static_cast<GLint>(newCapacity))

            resourceDispatcher.RetireAtlas(atlas.TextureHandle);
            atlas.TextureHandle = replacement;
            atlas.LayerCapacity = newCapacity;
        };
    EnsureAtlas(renderKit.CSMAtlas, renderPacket.GetReadBuffer().RequiredCSMLayers, RenderKit::ShadowAtlas::CSMResolution);
    EnsureAtlas(renderKit.SpotShadowAtlas, renderPacket.GetReadBuffer().RequiredSpotLayers, RenderKit::ShadowAtlas::SpotResolution);
    EnsureAtlas(renderKit.PointShadowAtlas, renderPacket.GetReadBuffer().RequiredPointLayers, RenderKit::ShadowAtlas::PointResolution);
    if (!renderPacket.GetReadBuffer().ShadowSSBOData.empty())
    {
        PITAYA_CHECK(Pitaya::Graphic::GetShaderStorageBuffer(renderKit.ShadowSSBO.Handle, shaderStorageBuffer))
        size_t requiredSize = renderPacket.GetReadBuffer().ShadowSSBOData.size();

        glBindBufferBase(GL_SHADER_STORAGE_BUFFER,
            static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::Shadow),
            shaderStorageBuffer.Id);

        if (requiredSize > renderKit.ShadowSSBO.Capacity)
        {
            renderKit.ShadowSSBO.Capacity = requiredSize + (requiredSize / 2);
            glNamedBufferData(shaderStorageBuffer.Id,
                static_cast<GLsizeiptr>(renderKit.ShadowSSBO.Capacity),
                nullptr, GL_DYNAMIC_DRAW);
        }

        glNamedBufferSubData(shaderStorageBuffer.Id, 0,
            static_cast<GLsizeiptr>(requiredSize),
            renderPacket.GetReadBuffer().ShadowSSBOData.data());
    }
    auto BindShadowAtlas = [](const RenderKit::ShadowAtlas& atlas, uint32_t unit)
        {
            Pitaya::Graphic::Texture2DArray tex;
            PITAYA_CHECK(Pitaya::Graphic::GetTexture2DArray(atlas.TextureHandle, tex))
            glActiveTexture(GL_TEXTURE0 + unit);
            glBindTexture(GL_TEXTURE_2D_ARRAY, tex.Id);
        };
    BindShadowAtlas(renderKit.CSMAtlas, static_cast<uint32_t>(Pitaya::Graphic::TextureSlot::CSM));
    BindShadowAtlas(renderKit.SpotShadowAtlas, static_cast<uint32_t>(Pitaya::Graphic::TextureSlot::SPOT));
    BindShadowAtlas(renderKit.PointShadowAtlas, static_cast<uint32_t>(Pitaya::Graphic::TextureSlot::POINT));

    // Upload the scene parameters to the SceneInfo UBO.
    Pitaya::Render::SceneInfo sceneInfo = {};
    const auto& setup = renderPacket.GetReadBuffer().SceneInfoSetup;
    sceneInfo.AmbientColor = setup.AmbientColor;
    sceneInfo.DeltaTime = setup.DeltaTime;
    Pitaya::Graphic::TextureCubemap cubemap;
    if (Pitaya::Graphic::GetTextureCubemap(setup.EnvCubemapHandle, cubemap))
        { sceneInfo.EnvCubemapHandle = cubemap.SamplerId; }
    if (Pitaya::Graphic::GetTextureCubemap(setup.IrradianceHandle, cubemap))
        { sceneInfo.IrradianceHandle = cubemap.SamplerId; }
    if (Pitaya::Graphic::GetTextureCubemap(setup.PrefilteredHandle, cubemap))
        { sceneInfo.PrefilteredHandle = cubemap.SamplerId; }
    Pitaya::Graphic::Texture2D tex2D;
    PITAYA_CHECK(Pitaya::Graphic::GetTexture2D(setup.BRDFLUTHandle, tex2D) && tex2D.SamplerId)
    sceneInfo.BRDFLUTHandle = tex2D.SamplerId;
    Pitaya::Graphic::UniformBuffer ubo;
    PITAYA_CHECK(Pitaya::Graphic::GetUniformBuffer(renderKit.SceneInfoUBO.Handle, ubo))
    glNamedBufferSubData(ubo.Id, 0, sizeof(Pitaya::Render::SceneInfo), &sceneInfo);
}
void Pitaya::Render::Renderer::SwapBuffer() const
{
    glfwSwapBuffers(backendStorage.Cast<OpenGLGraphicsContext>().Window);
}
Pitaya::Render::Renderer::Fence Pitaya::Render::Renderer::InsertFence() const
{
    GLsync sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    PITAYA_CHECK(sync)
    // Upload-only submissions must make progress even if there is no subsequent swap.
    glFlush();
    return { reinterpret_cast<uint64_t>(sync) };
}
bool Pitaya::Render::Renderer::WaitFence(const Fence& fence, bool wait) const
{
    const auto sync = reinterpret_cast<GLsync>(fence.Handle);
    const GLenum result = glClientWaitSync(sync, 0, wait ? GL_TIMEOUT_IGNORED : 0);
    if (!wait && result == GL_TIMEOUT_EXPIRED)
        return false;

    PITAYA_CHECK(result == GL_ALREADY_SIGNALED || result == GL_CONDITION_SATISFIED)
    glDeleteSync(sync);
    return true;
}

void Pitaya::Render::Renderer::ExecuteCommand(const Pitaya::Render::BeginShadowPassCommand* command) const
{
    // Select the shadow atlas for this light type.
    Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle atlasTextureHandle;
    uint32_t layerCapacity = 0;
    switch (command->LightType)
    {
        case 0:
            atlasTextureHandle = renderKit.CSMAtlas.TextureHandle;
            layerCapacity = renderKit.CSMAtlas.LayerCapacity;
            break;

        case 1:
            atlasTextureHandle = renderKit.PointShadowAtlas.TextureHandle;
            layerCapacity = renderKit.PointShadowAtlas.LayerCapacity;
            break;

        case 2:
            atlasTextureHandle = renderKit.SpotShadowAtlas.TextureHandle;
            layerCapacity = renderKit.SpotShadowAtlas.LayerCapacity;
            break;

        default:
            PITAYA_CHECK(false && "Unknown shadow light type")
    }
    PITAYA_CHECK(command->Layer < layerCapacity)

    // Resolve the texture array and shadow framebuffer handles.
    Pitaya::Graphic::Texture2DArray texArray;
    Pitaya::Graphic::FrameBuffer shadowFbo;
    PITAYA_CHECK(Pitaya::Graphic::GetTexture2DArray(atlasTextureHandle, texArray))
    PITAYA_CHECK(Pitaya::Graphic::GetFrameBuffer(renderKit.Specific.ShadowFBO, shadowFbo))
    // Attach the selected atlas layer as the depth attachment of the shadow framebuffer.
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo.Id);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
        texArray.Id, 0, static_cast<GLint>(command->Layer));
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    // Viewport + Clear
    glViewport(0, 0, static_cast<GLsizei>(command->Resolution), static_cast<GLsizei>(command->Resolution));
    glClear(GL_DEPTH_BUFFER_BIT);

    // Write only depth and cull front faces.
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);

    // Shadow passes do not use the stencil buffer.
    glDisable(GL_STENCIL_TEST);

    // Upload the shadow view-projection matrix to the CameraSnapshot UBO.
    struct ShadowCameraBlock
    {
        glm::mat4 View;
        glm::mat4 Projection;
        glm::mat4 ViewProjection;
        glm::vec4 Position;
    };

    ShadowCameraBlock camBlock;
    camBlock.View = glm::mat4(1.0f);
    camBlock.Projection = glm::mat4(1.0f);
    camBlock.ViewProjection = command->ShadowViewProjection;
    camBlock.Position = glm::vec4(0.0f);

    Pitaya::Graphic::UniformBuffer cameraUbo;
    PITAYA_CHECK(Pitaya::Graphic::GetUniformBuffer(renderKit.CameraSnapshotUBO.Handle, cameraUbo))
    glNamedBufferSubData(cameraUbo.Id, 0, sizeof(ShadowCameraBlock), &camBlock);
}
void Pitaya::Render::Renderer::ExecuteCommand(const Pitaya::Render::DrawSkyboxCommand*) const
{
    Pitaya::Graphic::Shader skyboxShader;
    PITAYA_CHECK(Pitaya::Graphic::GetShader(renderKit.SkyBox.ShaderHandle, skyboxShader))

    glUseProgram(skyboxShader.Id);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);

    Pitaya::Graphic::VertexArray vao;
    PITAYA_CHECK(Pitaya::Graphic::GetVertexArray(renderKit.Fallback.VAOHandle, vao))
    glBindVertexArray(vao.Id);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr);

    glEnable(GL_CULL_FACE);
}
void Pitaya::Render::Renderer::ExecuteCommand(const Pitaya::Render::BeginPassCommand* command) const
{
    // Restore the render state changed by the shadow pass.
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glCullFace(GL_BACK);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glStencilMask(0xFF);

    // Update the camera UBO.
    Pitaya::Graphic::UniformBuffer cameraUbo;
    PITAYA_CHECK(Pitaya::Graphic::GetUniformBuffer(renderKit.CameraSnapshotUBO.Handle, cameraUbo))
    glNamedBufferSubData(cameraUbo.Id, 0, sizeof(Pitaya::Core::CameraSnapshot), &command->CameraSnapshot);

    // Refresh the light SSBO for this pass.
    Pitaya::Graphic::ShaderStorageBuffer lightsSSBO;
    PITAYA_CHECK(Pitaya::Graphic::GetShaderStorageBuffer(renderKit.SceneLightsSSBO.Handle, lightsSSBO))
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER,
        static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::SceneLights),
        lightsSSBO.Id);

    // Pad the light count with three uints to form a 16-byte header.
    uint32_t lightHeader[4] = { command->LightCount, 0, 0, 0 };
    glNamedBufferSubData(lightsSSBO.Id, 0, sizeof(lightHeader), lightHeader);

    // Upload the range of lights for this pass.
    if (command->LightCount > 0)
    {
        size_t headerSize = 4 * sizeof(uint32_t);
        size_t dataSize = command->LightCount * sizeof(Pitaya::Render::LightInfo);
        const auto& lights = renderPacket.GetReadBuffer().Lights;
        PITAYA_CHECK(command->LightDataOffset <= lights.size() && command->LightCount <= lights.size() - command->LightDataOffset)
        const auto* passLights = lights.data() + command->LightDataOffset;
        glNamedBufferSubData(lightsSSBO.Id, headerSize, dataSize, passLights);
    }

    // Bind and clear the target framebuffer.
    Pitaya::Graphic::FrameBuffer fbo;
    PITAYA_CHECK(Pitaya::Graphic::GetFrameBuffer(command->SceneFrameBufferHandle, fbo))
    glBindFramebuffer(GL_FRAMEBUFFER, fbo.Id);
    glViewport(command->Rect.Position.x, command->Rect.Position.y, command->Rect.Size.x, command->Rect.Size.y);
    glClearColor(command->ClearColor.r, command->ClearColor.g, command->ClearColor.b, command->ClearColor.a);

    GLbitfield clearBit = GL_COLOR_BUFFER_BIT;
    if (command->ClearDepth) { glClearDepth(1.0f); clearBit |= GL_DEPTH_BUFFER_BIT; }
    if (command->ClearStencil) { glClearStencil(0x00); clearBit |= GL_STENCIL_BUFFER_BIT; }
    glClear(clearBit);
}
void Pitaya::Render::Renderer::ExecuteCommand(const Pitaya::Render::InstancedDrawCommand* command) const
{
    if (command->InstanceCount == 0) { return; }

    Pitaya::Graphic::VertexArray vertexArray;
    if (!Pitaya::Graphic::GetVertexArray(command->VertexArrayHandle, vertexArray))
    {
        PITAYA_CHECK(command->VertexArrayHandle != renderKit.Fallback.VAOHandle)
        return;
    }

    Pitaya::Graphic::Shader shader;
    if (!Pitaya::Graphic::GetShader(command->ShaderHandle, shader))
    {
        // A zero material ID selects a built-in depth or fallback shader.
        PITAYA_CHECK(command->MaterialId != 0)
        PITAYA_CHECK(Pitaya::Graphic::GetShader(renderKit.Fallback.ShaderHandle, shader))
    }

    if (command->CullFace)
    {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
    }
    else
    {
        glDisable(GL_CULL_FACE);
    }

    if (command->DepthTest)
    {
        glEnable(GL_DEPTH_TEST);
    }
    else
    {
        glDisable(GL_DEPTH_TEST);
    }

    if (command->Blend)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    else
    {
        glDisable(GL_BLEND);
    }

    glUseProgram(shader.Id);
    glBindVertexArray(vertexArray.Id);

    // Convert the first index to a byte offset in the element buffer.
    void* indicesOffset = (void*)(uintptr_t)(command->BaseIndex * sizeof(uint32_t));
    glDrawElementsInstancedBaseVertexBaseInstance(
        GL_TRIANGLES,           // mode
        command->IndexCount,    // count (indices per instance)
        GL_UNSIGNED_INT,        // type
        indicesOffset,          // indices (byte offset in the EBO)
        command->InstanceCount, // instancecount (instances in this draw)
        command->BaseVertex,    // basevertex (vertex offset in the VBO)
        command->BaseInstance); // baseinstance (first instance in the SSBO)
}
void Pitaya::Render::Renderer::ExecuteCommand(const Pitaya::Render::PostProcessCommand* command) const
{
    // Update the uniforms for this post-processing step.
    if (command->PostProcessStep.Size > 0)
    {
        PITAYA_CHECK(command->PostProcessStep.Size <= command->PostProcessStep.ShaderParams.size())
        Pitaya::Graphic::UniformBuffer ubo;
        PITAYA_CHECK(Pitaya::Graphic::GetUniformBuffer(renderKit.PostProcessParamsUBO.Handle, ubo))
        glNamedBufferSubData(ubo.Id, 0, command->PostProcessStep.Size, command->PostProcessStep.ShaderParams.data());
    }

    // Resolve the multisampled color buffer into a single-sample texture.
    if (command->ResolveMSAA)
    {
        Pitaya::Graphic::FrameBuffer resolveFbo;
        PITAYA_CHECK(Pitaya::Graphic::GetFrameBuffer(command->ResolveFrameBufferHandle, resolveFbo))
        PITAYA_CHECK(resolveFbo.InternalId)
        // Read from the multisampled framebuffer.
        glBindFramebuffer(GL_READ_FRAMEBUFFER, resolveFbo.Id);
        // Write to the single-sample intermediate framebuffer.
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolveFbo.InternalId);

        // Combine the samples into one color per pixel.
        glBlitFramebuffer(
            0, 0, command->ResolveSize.x, command->ResolveSize.y,
            0, 0, command->ResolveSize.x, command->ResolveSize.y,
            GL_COLOR_BUFFER_BIT,
            GL_NEAREST);
    }

    // Set up the post-processing shader and framebuffers.
    Pitaya::Graphic::Shader shader;
    Pitaya::Graphic::FrameBuffer readFbo;
    Pitaya::Graphic::FrameBuffer writeFbo;
    PITAYA_CHECK(Pitaya::Graphic::GetShader(command->ProcessShaderHandle, shader))
    PITAYA_CHECK(Pitaya::Graphic::GetFrameBuffer(command->ReadFrameBufferHandle, readFbo))
    PITAYA_CHECK(Pitaya::Graphic::GetFrameBuffer(command->WriteFrameBufferHandle, writeFbo))
    // Bind the destination framebuffer.
    glBindFramebuffer(GL_FRAMEBUFFER, writeFbo.Id);

    // Configure render state for post-processing.
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glUseProgram(shader.Id);

    GLuint textureToRead = (readFbo.Specification.Samples > 1) ?
        readFbo.InternalColorAttachmentId :
        readFbo.ColorAttachmentId;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureToRead);

    // Draw a full-screen triangle.
    Pitaya::Graphic::VertexArray emptyVao;
    PITAYA_CHECK(Pitaya::Graphic::GetVertexArray(renderKit.Specific.EmptyVAOHandle, emptyVao))
    glBindVertexArray(emptyVao.Id);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // Restore depth testing and writes, then unbind the VAO and texture.
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}
void Pitaya::Render::Renderer::ExecuteCommand(const Pitaya::Render::BlitToScreenCommand* command) const
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0); // Bind the default framebuffer for presentation.
    glViewport(0, 0, command->Size.x, command->Size.y);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    Pitaya::Graphic::Shader blitShader;
    Pitaya::Graphic::FrameBuffer finalFbo;
    Pitaya::Graphic::VertexArray vao;
    PITAYA_CHECK(Pitaya::Graphic::GetShader(renderKit.PostProcessShader.BlitShaderHandle, blitShader))
    PITAYA_CHECK(Pitaya::Graphic::GetFrameBuffer(renderKit.MainDisplayRenderTarget.FinalFrameBufferHandle, finalFbo))
    PITAYA_CHECK(Pitaya::Graphic::GetVertexArray(renderKit.Specific.EmptyVAOHandle, vao))
    glUseProgram(blitShader.Id);
    glActiveTexture(GL_TEXTURE0);

    // The final framebuffer is single-sampled, so its color attachment can be sampled directly.
    glBindTexture(GL_TEXTURE_2D, finalFbo.ColorAttachmentId);

    glBindVertexArray(vao.Id);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

bool Pitaya::Render::Renderer::Bake(const Pitaya::Render::IBLBakeInput& input) const
{
    Pitaya::Graphic::VertexArray emptyVAO;
    Pitaya::Graphic::Shader equirectShader, irradianceShader, prefilterShader;
    Pitaya::Graphic::FrameBuffer bakeFbo;
    Pitaya::Graphic::Texture2D equirectTex;
    Pitaya::Graphic::TextureCubemap envCubemap, irradianceCubemap, prefilteredCubemap;
    PITAYA_CHECK(Pitaya::Graphic::GetShader(renderKit.IBL.EquirectToCubemapShaderHandle, equirectShader))
    PITAYA_CHECK(Pitaya::Graphic::GetShader(renderKit.IBL.IrradianceShaderHandle, irradianceShader))
    PITAYA_CHECK(Pitaya::Graphic::GetShader(renderKit.IBL.PrefilterShaderHandle, prefilterShader))
    PITAYA_CHECK(Pitaya::Graphic::GetFrameBuffer(renderKit.IBL.BakeFBOHandle, bakeFbo))
    PITAYA_CHECK(Pitaya::Graphic::GetVertexArray(renderKit.Specific.EmptyVAOHandle, emptyVAO))

    if (!Pitaya::Graphic::GetTexture2D(input.Equirect, equirectTex) ||
        !Pitaya::Graphic::GetTextureCubemap(input.EnvCubemap, envCubemap) ||
        !Pitaya::Graphic::GetTextureCubemap(input.Irradiance, irradianceCubemap) ||
        !Pitaya::Graphic::GetTextureCubemap(input.Prefiltered, prefilteredCubemap))
        return false;

    glBindVertexArray(emptyVAO.Id);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);

    glBindFramebuffer(GL_FRAMEBUFFER, bakeFbo.Id);
    // Equirect -> Cubemap (6 pass, 512x512)
    {
        glUseProgram(equirectShader.Id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, equirectTex.Id);
        glViewport(0, 0, 512, 512);

        for (uint32_t face = 0; face < 6; ++face)
        {
            glUniform1i(0, static_cast<int>(face));
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, envCubemap.Id, 0);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }

        // GGX prefiltering uses the sampling PDF to select cubemap mip levels and suppress fireflies.
        glBindTexture(GL_TEXTURE_CUBE_MAP, envCubemap.Id);
        glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    }

    // Irradiance Convolution (6 pass, 32x32)
    {
        glUseProgram(irradianceShader.Id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, envCubemap.Id);
        glViewport(0, 0, 32, 32);

        for (uint32_t face = 0; face < 6; ++face)
        {
            glUniform1i(0, static_cast<int>(face));
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, irradianceCubemap.Id, 0);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }
    }

    // GGX Prefilter (6 face x 6 mip = 36 pass, 256x256)
    {
        glUseProgram(prefilterShader.Id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, envCubemap.Id);

        uint32_t maxMip = 6;
        for (uint32_t mip = 0; mip < maxMip; ++mip)
        {
            uint32_t mipSize = 256 >> mip;
            glViewport(0, 0, mipSize, mipSize);

            float roughness = static_cast<float>(mip) / static_cast<float>(maxMip - 1);
            glUniform1f(1, roughness);

            for (uint32_t face = 0; face < 6; ++face)
            {
                glUniform1i(0, static_cast<int>(face));
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                    GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, prefilteredCubemap.Id, mip);
                glDrawArrays(GL_TRIANGLES, 0, 3);
            }
        }
    }

    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 0, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_CULL_FACE);
    glEnable(GL_STENCIL_TEST);
    glEnable(GL_DEPTH_TEST);
    return true;
}
bool Pitaya::Render::Renderer::Bake(const Pitaya::Render::BRDFLUTBakeInput& input) const
{
    Pitaya::Graphic::VertexArray emptyVAO;
    Pitaya::Graphic::Shader shader;
    Pitaya::Graphic::FrameBuffer fbo;
    Pitaya::Graphic::Texture2D lutTex;
    PITAYA_CHECK(Pitaya::Graphic::GetShader(renderKit.IBL.BRDFLUTGenShaderHandle, shader))
    PITAYA_CHECK(Pitaya::Graphic::GetFrameBuffer(renderKit.IBL.BakeFBOHandle, fbo))
    PITAYA_CHECK(Pitaya::Graphic::GetVertexArray(renderKit.Specific.EmptyVAOHandle, emptyVAO))

    if (!Pitaya::Graphic::GetTexture2D(input.Output, lutTex))
        return false;

    glBindVertexArray(emptyVAO.Id);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo.Id);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, lutTex.Id, 0);
    glUseProgram(shader.Id);
    glViewport(0, 0, static_cast<GLsizei>(input.Resolution), static_cast<GLsizei>(input.Resolution));
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 0, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_CULL_FACE);
    glEnable(GL_STENCIL_TEST);
    glEnable(GL_DEPTH_TEST);
    return true;
}
#endif
