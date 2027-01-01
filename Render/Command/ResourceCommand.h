#pragma once

#include<Core/Container/SlotMap.h>
#include<Import/Common/ImportResult.h>
#include<cstddef>
#include<variant>

namespace Pitaya::Render
{
    enum class ResourceType : uint8_t
    {
        Texture,
        Shader,
        Mesh,
        RenderTarget,
        SkyBox,
        Invalid
    };

    // Retire composite objects as a unit, including the buffers owned by a VAO.
    struct ResourceHandles
    {
        Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle Texture2DHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle TextureCubemapHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle ShaderHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle VertexArrayHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle VertexBufferHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle IndexBufferHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle SceneFrameBufferHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle FinalFrameBufferHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle EquirectHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle EnvCubemapHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle IrradianceHandle;
        Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle PrefilteredHandle;
        std::array<Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle, 2> PingPongFrameBufferHandles = {};
    };

    struct ResourceCommand
    {
        std::variant<std::monostate,
            Pitaya::Import::Texture2DImportResult,
            Pitaya::Import::TextureCubemapImportResult,
            Pitaya::Import::ShaderImportResult,
            Pitaya::Import::StaticMeshImportResult,
            Pitaya::Import::SkinnedMeshImportResult,
            Pitaya::Import::RenderTargetImportResult,
            Pitaya::Import::SkyBoxImportResult,
            ResourceHandles> Data;
        Pitaya::Core::GUID Id;
        uint64_t Revision = 0;
        ResourceType Type = ResourceType::Invalid;
    };

    struct ResourceResult
    {
        Pitaya::Core::GUID Id;
        uint64_t Revision = 0;
        ResourceType Type = ResourceType::Invalid;
        ResourceHandles Handles;
        bool Success = false;
    };
}
