#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/Storage/Storage.h>
#include<Core/Camera/CameraSnapshot.h>
#include<Core/Container/ThreadSafe/ThreadSafeQueue.h>
#include<Core/Utils/Console.h>
#include<Core/Utils/System.h>
#include<Core/Utils/Check.h>
#include<Context/Common/Module.h>

#include<Hook/def.h>

#include<Thread/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>
#include<Config/Common/FunctionTable.h>
#include<Window/Common/FuncTable.h>
#include<Time/Common/FuncTable.h>

#include<Render/Common/API.h>
#include<Render/Common/RenderCommandType.h>
#include<Render/Common/RenderQueue.h>
#include<Render/Common/InstanceInfo.h>
#include<Render/Common/LightInfo.h>
#include<Render/Common/ShadowInfo.h>
#include<Render/Common/SceneInfo.h>
#include<Render/Command/BeginPassCommand.h>
#include<Render/Command/DrawCommand.h>
#include<Render/Command/InstancedDrawCommand.h>
#include<Render/Command/BlitToScreenCommand.h>
#include<Render/Command/PostProcessCommand.h>
#include<Render/Command/BeginShadowPassCommand.h>
#include<Render/Command/DrawSkyboxCommand.h>
#include<Render/Command/ResourceCommand.h>
#include<Render/Bake-Input/IBLBakeInput.h>
#include<Render/Bake-Input/BRDFLUTBakeInput.h>
#include<Render/Specific/RenderPass.h>
#include<Render/Specific/RenderItem.h>
#include<Render/Specific/LightShadowSetup.h>
#include<Render/Specific/ShadowPassSetup.h>
#include<Render/Specific/SceneInfoSetup.h>
#include<Render/Specific/SceneEnv.h>

#include<Graphic/Common/FuncTable.h>
#include<Graphic/Common/TextureType.h>
#include<Graphic/Common/BindPoint.h>
#include<Graphic/Frontend/Buffer/VertexBuffer.h>
#include<Graphic/Frontend/Buffer/VertexArray.h>
#include<Graphic/Frontend/Buffer/FrameBuffer.h>

#include<Asset/Common/Shader.h>
#include<Asset/Common/Texture.h>
#include<Asset/Common/TextureUsage.h>
#include<Asset/Common/Material.h>
#include<Asset/Common/RenderTarget.h>
#include<Asset/Common/SkyBox.h>
#include<Asset/Common/Mesh.h>

#include<Application/Built-in.h>

#include<eastl/fixed_vector.h>
#include<eastl/unordered_map.h>
#include<eastl/vector.h>
#include<eastl/vector_map.h>
#include<span>
#include<memory>
#include<array>
#include<chrono>
#include<queue>
#include<numeric>
#include<type_traits>
#include<utility>
#include<variant>
#include<cstring>
#include<stdexcept>
#include<algorithm>
#include<condition_variable>
#include<mutex>
#include<functional>
#include<optional>
#include<cstddef>
#include<cstdint>
#include<future>
#include<filesystem>
#include<fstream>

namespace Pitaya::Render
{
    class Renderer
    {
    public:
        struct Factory
        {
            friend class Pitaya::Engine::Module<Renderer>;
        private:
            static Renderer* Create()
            {
                return PITAYA_NEW(Renderer);
            }
            static void Destroy(Renderer* renderer)
            {
                PITAYA_DELETE(renderer);
            }
            static bool Initialize(Renderer* renderer)
            {
                return renderer->Initialize();
            }
            static void Release(Renderer* renderer)
            {
                renderer->Release();
            }
            static bool Startup(Renderer* renderer, void* nativeWindow)
            {
                return renderer->Startup(nativeWindow);
            }
            static void Shutdown(Renderer* renderer)
            {
                renderer->Shutdown();
            }
        };
        struct Callback
        {
            friend class Pitaya::Engine::Module<Renderer>;
        private:
            static void OnCreateCompleted(Renderer*) noexcept
            {

            }
            static void OnCreateFailed(Renderer*) noexcept
            {

            }
            static void OnDestroyCompleted() noexcept
            {

            }
            static void OnDestroyFailed() noexcept
            {

            }
            static void OnInitializeCompleted(Renderer*) noexcept
            {

            }
            static void OnInitializeFailed(Renderer*) noexcept
            {

            }
            static void OnReleaseCompleted(Renderer*) noexcept
            {

            }
            static void OnReleaseFailed(Renderer*) noexcept
            {

            }
            static void OnStartupCompleted(Renderer*) noexcept
            {

            }
            static void OnStartupFailed(Renderer* renderer) noexcept
            {
                renderer->Shutdown();
            }
            static void OnShutdownCompleted(Renderer*) noexcept
            {

            }
            static void OnShutdownFailed(Renderer*) noexcept
            {

            }
        };

    private:
        struct Fence
        {
            uint64_t Handle = 0;
            uint64_t Value = 0;    // Timeline target. Binary fences use zero.

            explicit constexpr operator bool() const noexcept
            {
                return Handle != 0;
            }
        };

    public:
        struct RenderKit
        {
            //Specific
            struct Specific
            {
                Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle EmptyVAOHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle ShadowFBO;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle DepthOnlyStaticShaderHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle DepthOnlySkinnedShaderHandle;
            } Specific;
            //Fallback
            struct Fallback
            {
                Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle VAOHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle ShaderHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle TextureHandle;
            } Fallback;
            //SkyBox
            struct SkyBox
            {
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle ShaderHandle;
            } SkyBox;
            //PostProcess Shader
            struct PostProcessShader
            {
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle BlitShaderHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle GammaCorrectionShaderHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle ToneMappingShaderHandle;
            } PostProcessShader;
            //Uniform Buffer
            struct UBO
            {
                Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle Handle;
            } CameraSnapshotUBO, PostProcessParamsUBO, SceneInfoUBO;
            //ShaderStorageBuffer
            struct SSBO
            {
                Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle Handle;
                size_t Capacity = 0;	// Allocated GPU buffer size in bytes.
            } InstanceModelTransformSSBO, BoneInverseMatriceSSBO, MaterialSSBO, SceneLightsSSBO, ShadowSSBO;
            //MainDisplayRT
            struct RenderTarget
            {
                Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle SceneFrameBufferHandle;
                std::array<Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle, 2> PingPongFrameBufferHandles = {};
                Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle FinalFrameBufferHandle;
            } MainDisplayRenderTarget;
            //Shadow
            struct ShadowAtlas
            {
                Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle TextureHandle;
                uint32_t LayerCapacity = 0;

                inline static constexpr const uint32_t CSMResolution = 2048;
                inline static constexpr const uint32_t SpotResolution = 1024;
                inline static constexpr const uint32_t PointResolution = 512;
            } CSMAtlas, SpotShadowAtlas, PointShadowAtlas;
            //IBL
            struct IBL
            {
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle EquirectToCubemapShaderHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle IrradianceShaderHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle PrefilterShaderHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle BRDFLUTGenShaderHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle BRDFLUTHandle;
                Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle BakeFBOHandle;
            } IBL;

            inline void Build(Pitaya::Core::PassKey<Pitaya::Render::Renderer>, const Pitaya::Render::Renderer* renderer)
            {
                Specific.EmptyVAOHandle = Pitaya::Graphic::CreateVertexArray();  PITAYA_CHECK(Specific.EmptyVAOHandle)
                CameraSnapshotUBO.Handle = Pitaya::Graphic::CreateUniformBuffer(sizeof(Pitaya::Core::CameraSnapshot),
                    static_cast<uint32_t>(Pitaya::Graphic::UBOBindPoint::CameraSnapshot));  PITAYA_CHECK(CameraSnapshotUBO.Handle)
                PostProcessParamsUBO.Handle = Pitaya::Graphic::CreateUniformBuffer(Pitaya::Render::PostProcessStep::UniformBufferBytes,
                    static_cast<uint32_t>(Pitaya::Graphic::UBOBindPoint::PostProcessUBO));  PITAYA_CHECK(PostProcessParamsUBO.Handle)
                SceneInfoUBO.Handle = Pitaya::Graphic::CreateUniformBuffer(sizeof(Pitaya::Render::SceneInfo),
                    static_cast<uint32_t>(Pitaya::Graphic::UBOBindPoint::SceneInfo));   PITAYA_CHECK(SceneInfoUBO.Handle)
                
                // Reserve space for 1,024 instances.
                InstanceModelTransformSSBO.Capacity = 1024 * sizeof(InstanceInfo);  
                InstanceModelTransformSSBO.Handle = Pitaya::Graphic::CreateShaderStorageBuffer(InstanceModelTransformSSBO.Capacity,
                    static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::InstanceModelTransform)); PITAYA_CHECK(InstanceModelTransformSSBO.Handle)

                // Reserve space for 4,096 bone matrices.
                BoneInverseMatriceSSBO.Capacity = 4096 * sizeof(glm::mat4);
                BoneInverseMatriceSSBO.Handle = Pitaya::Graphic::CreateShaderStorageBuffer(BoneInverseMatriceSSBO.Capacity,
                    static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::BoneInverseMatrice)); PITAYA_CHECK(BoneInverseMatriceSSBO.Handle)

                // Allocate the initial material buffer.
                MaterialSSBO.Capacity = 4096 * sizeof(float);
                MaterialSSBO.Handle = Pitaya::Graphic::CreateShaderStorageBuffer(static_cast<uint32_t>(MaterialSSBO.Capacity),
                    static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::Material)); PITAYA_CHECK(MaterialSSBO.Handle)

                // Reserve space for ten scene lights.
                SceneLightsSSBO.Capacity = 10 * sizeof(Pitaya::Render::LightInfo);
                SceneLightsSSBO.Handle = Pitaya::Graphic::CreateShaderStorageBuffer(SceneLightsSSBO.Capacity,
                    static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::SceneLights)); PITAYA_CHECK(SceneLightsSSBO.Handle)

                // blit
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_BLIT_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_BLIT_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    PostProcessShader.BlitShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(PostProcessShader.BlitShaderHandle)
                }
                // Gamma Correction
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_GAMMA_CORRECTION_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_GAMMA_CORRECTION_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    PostProcessShader.GammaCorrectionShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(PostProcessShader.GammaCorrectionShaderHandle)
                }
                // Tone Mapping
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_TONEMAPPING_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_TONEMAPPING_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    PostProcessShader.ToneMappingShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(PostProcessShader.ToneMappingShaderHandle)
                }

                Fallback.VAOHandle = Pitaya::Graphic::CreateVertexArray(); PITAYA_CHECK(Fallback.VAOHandle)
                auto fallbackVboData = Pitaya::Core::LoadBuiltInRC(IDR_ERROR_VERTICES); PITAYA_CHECK(fallbackVboData)
                auto fallbackIboData = Pitaya::Core::LoadBuiltInRC(IDR_ERROR_INDICES); PITAYA_CHECK(fallbackIboData)
                auto fallbackVBOHandle = Pitaya::Graphic::CreateVertexBuffer(
                    static_cast<const float*>(fallbackVboData.data), fallbackVboData.size,
                    {
                        { Pitaya::Graphic::ShaderVariableType::Float3, 0 },     // Position
                        { Pitaya::Graphic::ShaderVariableType::Float3, 1 },     // Normal
                        { Pitaya::Graphic::ShaderVariableType::Float2, 2 },     // UV
                        { Pitaya::Graphic::ShaderVariableType::Float4, 3 }      // Tangent
                    }); PITAYA_CHECK(fallbackVBOHandle)
                auto fallbackIBOHandle = Pitaya::Graphic::CreateIndexBuffer(
                    static_cast<const uint32_t*>(fallbackIboData.data), 36); PITAYA_CHECK(fallbackIBOHandle)
                PITAYA_CHECK(Pitaya::Graphic::LinkVertexArray(Fallback.VAOHandle, fallbackVBOHandle, fallbackIBOHandle))

                auto errTex = Pitaya::Core::LoadBuiltInRC(IDR_ERROR_TEXTURE); PITAYA_CHECK(errTex)
                Fallback.TextureHandle = Pitaya::Graphic::CreateTexture2D(errTex.data, 32, 32,
                    Pitaya::Graphic::PixelFormat::RGBA8, false, true); PITAYA_CHECK(Fallback.TextureHandle)
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_ERROR_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_ERROR_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    Fallback.ShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(Fallback.ShaderHandle)
                }

                //MainDisplayRenderTarget
                Pitaya::Graphic::FrameBufferSpecification mainSceneSpec = Pitaya::Config::GetMainSceneSpec();
                Pitaya::Graphic::FrameBufferSpecification mainPingPongSpec = Pitaya::Config::GetMainPingPongSpec();
                Pitaya::Graphic::FrameBufferSpecification mainFinalSpec = Pitaya::Config::GetMainFinalSpec();
                MainDisplayRenderTarget.SceneFrameBufferHandle = Pitaya::Graphic::CreateFrameBuffer(mainSceneSpec); PITAYA_CHECK(MainDisplayRenderTarget.SceneFrameBufferHandle)
                MainDisplayRenderTarget.PingPongFrameBufferHandles[0] = Pitaya::Graphic::CreateFrameBuffer(mainPingPongSpec); PITAYA_CHECK(MainDisplayRenderTarget.PingPongFrameBufferHandles[0])
                MainDisplayRenderTarget.PingPongFrameBufferHandles[1] = Pitaya::Graphic::CreateFrameBuffer(mainPingPongSpec); PITAYA_CHECK(MainDisplayRenderTarget.PingPongFrameBufferHandles[1])
                MainDisplayRenderTarget.FinalFrameBufferHandle = Pitaya::Graphic::CreateFrameBuffer(mainFinalSpec); PITAYA_CHECK(MainDisplayRenderTarget.FinalFrameBufferHandle)

                // Shadow
                Specific.ShadowFBO = Pitaya::Graphic::CreateEmptyFrameBuffer(); PITAYA_CHECK(Specific.ShadowFBO)
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_SHADOW_STATIC_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_SHADOW_STATIC_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    Specific.DepthOnlyStaticShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(Specific.DepthOnlyStaticShaderHandle)
                }
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_SHADOW_SKINNED_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_SHADOW_SKINNED_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    Specific.DepthOnlySkinnedShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(Specific.DepthOnlySkinnedShaderHandle)
                }
                ShadowSSBO.Capacity = 4096;
                ShadowSSBO.Handle = Pitaya::Graphic::CreateShaderStorageBuffer(static_cast<uint32_t>(ShadowSSBO.Capacity),
                    static_cast<uint32_t>(Pitaya::Graphic::SSBOBindPoint::Shadow)); PITAYA_CHECK(ShadowSSBO.Handle)

                // Allocate the initial layers for each shadow atlas.
                CSMAtlas.LayerCapacity = 4;
                CSMAtlas.TextureHandle = Pitaya::Graphic::CreateTexture2DArray(
                    CSMAtlas.CSMResolution, CSMAtlas.CSMResolution,
                    CSMAtlas.LayerCapacity, Pitaya::Graphic::PixelFormat::Depth32F); PITAYA_CHECK(CSMAtlas.TextureHandle)
                SpotShadowAtlas.LayerCapacity = 4;
                SpotShadowAtlas.TextureHandle = Pitaya::Graphic::CreateTexture2DArray(
                    SpotShadowAtlas.SpotResolution, SpotShadowAtlas.SpotResolution, 
                    SpotShadowAtlas.LayerCapacity, Pitaya::Graphic::PixelFormat::Depth32F); PITAYA_CHECK(SpotShadowAtlas.TextureHandle)
                PointShadowAtlas.LayerCapacity = 6;
                PointShadowAtlas.TextureHandle = Pitaya::Graphic::CreateTexture2DArray(
                    PointShadowAtlas.PointResolution, PointShadowAtlas.PointResolution,
                    PointShadowAtlas.LayerCapacity, Pitaya::Graphic::PixelFormat::Depth32F); PITAYA_CHECK(PointShadowAtlas.TextureHandle)

                // IBL
                IBL.BakeFBOHandle = Pitaya::Graphic::CreateEmptyFrameBuffer(); PITAYA_CHECK(IBL.BakeFBOHandle)
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_IBL_EQUIRECT_TO_CUBEMAP_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_IBL_EQUIRECT_TO_CUBEMAP_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    IBL.EquirectToCubemapShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(IBL.EquirectToCubemapShaderHandle)
                }
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_IBL_IRRADIANCE_CONVOLUTION_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_IBL_IRRADIANCE_CONVOLUTION_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    IBL.IrradianceShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(IBL.IrradianceShaderHandle)
                }
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_IBL_GGX_PREFILTER_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_IBL_GGX_PREFILTER_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    IBL.PrefilterShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(IBL.PrefilterShaderHandle)
                }
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_IBL_BRDF_LUT_GEN_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_IBL_BRDF_LUT_GEN_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    IBL.BRDFLUTGenShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(IBL.BRDFLUTGenShaderHandle)
                }
                {
                    // Allocate an empty RG16F texture for the BRDF lookup table.
                    IBL.BRDFLUTHandle = Pitaya::Graphic::CreateTexture2D(
                        nullptr, 512, 512, Pitaya::Graphic::PixelFormat::RG16F, false, false, Pitaya::Graphic::Texture2D::AddressMode::ClampToEdge); PITAYA_CHECK(IBL.BRDFLUTHandle)
                    PITAYA_CHECK(renderer->Bake({ IBL.BRDFLUTHandle, 512 })) // Bake the LUT into the texture.
                }

                // SkyBox
                {
                    auto vs = Pitaya::Core::LoadBuiltInRC(IDR_SKYBOX_VERTEX_SHADER); PITAYA_CHECK(vs)
                    auto fs = Pitaya::Core::LoadBuiltInRC(IDR_SKYBOX_FRAGMENT_SHADER); PITAYA_CHECK(fs)
                    SkyBox.ShaderHandle = Pitaya::Graphic::CreateShader(
                        static_cast<const char*>(vs.data), vs.size,
                        static_cast<const char*>(fs.data), fs.size);
                    PITAYA_CHECK(SkyBox.ShaderHandle)
                }
            }
        };
        class RenderPacket
        {
        public:
            struct Buffer
            {
                eastl::vector<std::byte> CommandBuffer;
                eastl::vector<InstanceInfo> InstanceInfo;
                eastl::vector<glm::mat4> BoneMatrices;
                eastl::vector<LightInfo> Lights;
                eastl::vector<std::byte> ShadowSSBOData;
                SceneInfoSetup SceneInfoSetup;
                uint32_t RequiredCSMLayers = 0;
                uint32_t RequiredSpotLayers = 0;
                uint32_t RequiredPointLayers = 0;

                inline void Clear() noexcept
                {
                    CommandBuffer.clear();
                    InstanceInfo.clear();
                    BoneMatrices.clear();
                    Lights.clear();
                    ShadowSSBOData.clear();
                    SceneInfoSetup = {};
                    RequiredCSMLayers = 0;
                    RequiredSpotLayers = 0;
                    RequiredPointLayers = 0;
                }
                inline void Reserve()
                {
                    CommandBuffer.reserve(64 * 1024);
                    InstanceInfo.reserve(1024);
                    BoneMatrices.reserve(1024);
                    Lights.reserve(10);
                    ShadowSSBOData.reserve(64 * 1024);
                }
            };

        private:
            struct alignas(16) CommandHeader
            {
                RenderCommandType type = RenderCommandType::Invalid;
                uint32_t size = 0;
            };

        public:
            RenderPacket() = default;
            ~RenderPacket() = default;

        public:
            RenderPacket(const RenderPacket&) = delete;
            RenderPacket& operator=(const RenderPacket&) = delete;
            RenderPacket(RenderPacket&&) = delete;
            RenderPacket& operator=(RenderPacket&&) = delete;

        public:
            inline void ParseCommand(const Pitaya::Render::Renderer* renderer)
            {
                size_t offset = 0;
                const size_t bufferSize = buffers[1 - writeIndex].CommandBuffer.size();
                auto* rawData = buffers[1 - writeIndex].CommandBuffer.data();
                while (offset < bufferSize)
                {
                    void* ptr = rawData + offset;
                    size_t space = bufferSize - offset;

                    PITAYA_CHECK(std::align(alignof(CommandHeader), sizeof(CommandHeader), ptr, space))

                    offset = static_cast<std::byte*>(ptr) - rawData;

                    CommandHeader header;
                    std::memcpy(&header, rawData + offset, sizeof(CommandHeader));
                    offset += sizeof(CommandHeader);

                    switch (header.type)
                    {
                        case Pitaya::Render::RenderCommandType::BeginPass:
                            renderer->ExecuteCommand(FetchCommand<Pitaya::Render::BeginPassCommand>(offset, header.size));
                            break;

                        case Pitaya::Render::RenderCommandType::InstanceDraw:
                            renderer->ExecuteCommand(FetchCommand<Pitaya::Render::InstancedDrawCommand>(offset, header.size));
                            break;

                        case Pitaya::Render::RenderCommandType::PostProcess:
                            renderer->ExecuteCommand(FetchCommand<Pitaya::Render::PostProcessCommand>(offset, header.size));
                            break;

                        case Pitaya::Render::RenderCommandType::BlitToScreen:
                            renderer->ExecuteCommand(FetchCommand<Pitaya::Render::BlitToScreenCommand>(offset, header.size));
                            break;

                        case Pitaya::Render::RenderCommandType::BeginShadowPass:
                            renderer->ExecuteCommand(FetchCommand<Pitaya::Render::BeginShadowPassCommand>(offset, header.size));
                            break;

                        case Pitaya::Render::RenderCommandType::DrawSkybox:
                            renderer->ExecuteCommand(FetchCommand<Pitaya::Render::DrawSkyboxCommand>(offset, header.size));
                            break;

                        case Pitaya::Render::RenderCommandType::Invalid:
                        default:
                            PITAYA_CHECK(false && "Unknown render command")
                    }
                }
                buffers[1 - writeIndex].Clear();	// clear buffer
                INVOKE_POSTRENDERPACKETPARSECOMMAND_HOOK
            }

        public:
            template <typename T>
            inline void PushCommand(const T& command)
            {
                static_assert(std::is_trivially_copyable<T>::value,
                    "Command must be trivially copyable (POD-like) for raw memory copy!");

                static_assert(alignof(T) <= alignof(CommandHeader));
                constexpr const size_t alignRequirement = alignof(CommandHeader);
                constexpr const size_t dataSize = sizeof(CommandHeader) + sizeof(T);

                size_t currentSize = buffers[writeIndex].CommandBuffer.size();
                size_t maxSpace = currentSize + dataSize + alignRequirement;

                buffers[writeIndex].CommandBuffer.resize(maxSpace);

                void* ptr = buffers[writeIndex].CommandBuffer.data() + currentSize;
                size_t space = dataSize + alignRequirement;

                void* alignedPtr = std::align(alignRequirement, dataSize, ptr, space);

                size_t alignedOffset = static_cast<std::byte*>(alignedPtr) - buffers[writeIndex].CommandBuffer.data();
                buffers[writeIndex].CommandBuffer.resize(alignedOffset + dataSize);

                std::byte* writePtr = buffers[writeIndex].CommandBuffer.data() + alignedOffset;

                CommandHeader header = { T::Type, static_cast<uint32_t>(sizeof(T)) };
                std::memcpy(writePtr, &header, sizeof(CommandHeader));
                std::memcpy(writePtr + sizeof(CommandHeader), &command, sizeof(T));
            }

        private:
            template <typename T>
            inline const T* FetchCommand(size_t& offset, uint32_t size) const
            {
                const auto& buffer = buffers[1 - writeIndex].CommandBuffer;
                PITAYA_CHECK(size == sizeof(T) && sizeof(T) <= buffer.size() - offset)
                const auto* ptr = reinterpret_cast<const T*>(buffer.data() + offset);
                offset += sizeof(T);
                return ptr;
            }

        public:
            inline bool IsRemain() const noexcept
            {
                return !buffers[1 - writeIndex].CommandBuffer.empty();
            }
            inline void EnqueueDrawCmd(DrawCommand&& cmd)
            {
                if (!cmd.BoneInverseMatrices || cmd.BoneInverseMatrices->empty())
                {
                    staticPass.emplace_back(std::move(cmd));
                }
                else
                {
                    skinnedPass.emplace_back(std::move(cmd));
                }
            }
            inline void CompilePass(Pitaya::Render::Renderer* renderer, bool sortByKey)
            {
                uint32_t beforeBatch = skinnedPass.size() + staticPass.size();
                if (beforeBatch == 0) { return; }

                auto ProcessQueue =
                    [&](eastl::vector<DrawCommand>& currentPass) -> uint32_t
                    {
                        if (currentPass.empty()) { return 0; }

                        static eastl::vector<uint32_t> sortedIndices;
                        if (sortByKey)
                        {
                            sortedIndices.resize(currentPass.size());
                            std::iota(sortedIndices.begin(), sortedIndices.end(), 0u);
                            std::sort(sortedIndices.begin(), sortedIndices.end(),
                                [&](uint32_t a, uint32_t b) { return currentPass[a].SortKey < currentPass[b].SortKey; });
                        }

                        bool isBatching = false;
                        uint32_t drawtimes = 0;
                        InstancedDrawCommand currentBatch;
                        uint32_t matByteOffset = 0;
                        for (size_t i = 0; i < currentPass.size(); ++i)
                        {
                            const auto& cmd = currentPass[sortByKey ? sortedIndices[i] : i];
                            bool canBatch = isBatching &&
                                cmd.VertexArrayHandle == currentBatch.VertexArrayHandle &&
                                cmd.ShaderHandle == currentBatch.ShaderHandle &&
                                cmd.BaseIndex == currentBatch.BaseIndex &&
                                cmd.BaseVertex == currentBatch.BaseVertex &&
                                cmd.IndexCount == currentBatch.IndexCount &&
                                cmd.MaterialId == currentBatch.MaterialId &&
                                cmd.DepthTest == currentBatch.DepthTest &&
                                cmd.Blend == currentBatch.Blend &&
                                cmd.CullFace == currentBatch.CullFace;

                            if (!canBatch)
                            {
                                if (isBatching) { PushCommand(currentBatch); drawtimes++; }
                                isBatching = true;

                                currentBatch.VertexArrayHandle = cmd.VertexArrayHandle;
                                currentBatch.MaterialId = cmd.MaterialId;
                                currentBatch.IndexCount = cmd.IndexCount;
                                currentBatch.BaseIndex = cmd.BaseIndex;
                                currentBatch.BaseVertex = cmd.BaseVertex;
                                currentBatch.DepthTest = cmd.DepthTest;
                                currentBatch.Blend = cmd.Blend;
                                currentBatch.CullFace = cmd.CullFace;
                                currentBatch.ShaderHandle = cmd.ShaderHandle;
                                currentBatch.InstanceCount = 0;
                                currentBatch.BaseInstance = static_cast<uint32_t>(buffers[writeIndex].InstanceInfo.size());
                                matByteOffset = renderer->resourceDispatcher.GetMaterialPool().Acquire(cmd.MaterialPtr);
                            }

                            const auto bones = AppendBones(cmd.BoneInverseMatrices);
                            buffers[writeIndex].InstanceInfo.push_back({ cmd.ModelMatrix, glm::transpose(glm::inverse(cmd.ModelMatrix)),
                                { cmd.ReceiveShadow, matByteOffset, bones.x, bones.y } });
                            currentBatch.InstanceCount++;
                        }

                        if (isBatching) { PushCommand(currentBatch); drawtimes++; }
                        currentPass.clear();
                        return drawtimes;
                    };

                // Submit all skinned batches before any static batches.
                [[maybe_unused]] uint32_t afterBatch = 0;
                afterBatch += ProcessQueue(skinnedPass);	 // Skinned meshes first.
                afterBatch += ProcessQueue(staticPass);	 // Static meshes follow.

#if defined(PITAYA_RENDER_TRACE)
                Pitaya::Core::Print(Pitaya::Core::Color::Red, "[Batch] Before:%u to After:%u", beforeBatch, afterBatch);
#endif
            }
            inline void SwapBuffer()
            {
                boneOffsets.clear();
                writeIndex = 1 - writeIndex;
                INVOKE_POSTRENDERPACKETSWAPBUFFER_HOOK
            }
            inline void Reserve()
            {
                buffers[0].Reserve();
                buffers[1].Reserve();
                skinnedPass.reserve(1024);
                staticPass.reserve(1024);
            }
            inline void Clear()
            {
                boneOffsets.clear();
                buffers[0].Clear();
                buffers[1].Clear();
                skinnedPass.clear();
                staticPass.clear();
            }

        public:
            inline const auto& GetWriteBuffer() const noexcept
            {
                return buffers[writeIndex];
            }
            inline const auto& GetReadBuffer() const noexcept
            {
                return buffers[1 - writeIndex];
            }
            inline auto& GetWriteBuffer() noexcept
            {
                return buffers[writeIndex];
            }
            inline auto& GetReadBuffer() noexcept
            {
                return buffers[1 - writeIndex];
            }

        private:
            inline glm::uvec2 AppendBones(const eastl::vector<glm::mat4>* palette)
            {
                if (!palette || palette->empty())
                    return { 0, 0 };

                // Share one snapshot across all submeshes and shadow passes using this palette.
                auto& matrices = buffers[writeIndex].BoneMatrices;
                auto [it, inserted] = boneOffsets.emplace(palette, static_cast<uint32_t>(matrices.size()));
                if (inserted)
                {
                    if (palette->size() > UINT32_MAX - matrices.size())
                        throw std::length_error("Bone matrix offset overflow.");

                    matrices.insert(matrices.end(), palette->begin(), palette->end());
                }
                return { it->second, static_cast<uint32_t>(palette->size()) };
            }

        private:
            uint32_t writeIndex = 0;
            std::array<Buffer, 2> buffers;	// [writeIndex] = main thread write, [1-writeIndex] = render thread read
            eastl::vector<DrawCommand> skinnedPass;
            eastl::vector<DrawCommand> staticPass;
            eastl::vector_map<const eastl::vector<glm::mat4>*, uint32_t, std::less<>> boneOffsets;
        };
        class ResourceDispatcher
        {
        public:
            class MaterialPool
            {
            public:
                // PBR fits one slot. Larger layouts occupy consecutive slots.
                inline static constexpr uint32_t SlotSize = 96;

            public:
                struct Update
                {
                    uint32_t Offset;
                    uint32_t Size;
                    size_t DataOffset;
                    size_t TextureStart;
                    uint32_t TextureCount;
                };
                struct UploadBuffer
                {
                    eastl::vector<Update> Updates;
                    eastl::vector<std::byte> Data;
                    eastl::vector<uint32_t> TextureOffsets;

                    inline void Reserve()
                    {
                        Updates.reserve(64);
                        Data.reserve(64 * SlotSize);
                        TextureOffsets.reserve(64 * 6);
                    }
                    inline void Clear() noexcept
                    {
                        Updates.clear();
                        Data.clear();
                        TextureOffsets.clear();
                    }
                };

            private:
                // Each live material keeps its own comparison block. Overflow storage is reused.
                struct Block
                {
                    bool HasTexture = false;
                    uint32_t Offset = 0;
                    eastl::fixed_vector<std::byte, SlotSize> Data;
                    eastl::fixed_vector<uint32_t, 6> TextureOffsets;
                };

            private:
                struct Entry
                {
                    Block Params;
                    uint64_t Frame = 0;
                    uint32_t DrawOffset = 0;
                    Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle Shader;
                };
                struct Range
                {
                    uint32_t Offset;
                    uint32_t Size;
                };

            public:
                inline void Reserve()
                {
                    entries.reserve(128);
                    for (auto& buffer : buffers)
                        buffer.Reserve();

                    // Slot zero always contains a valid PBR block using the render kit's fallback texture.
                    Pitaya::Asset::Material fallback;
                    const auto layout = Pitaya::Asset::MaterialData::CreateLayout();
                    PITAYA_CHECK(layout.TotalBytes == SlotSize)
                    Block block;
                    InitializeBlock(block, layout);
                    Capture(block, &fallback, layout);
                    Stage(block);
                }
                inline void Clear()
                {
                    entries.clear();
                    freeRanges.clear();
                    retired.clear();
                    for (auto& buffer : buffers)
                        buffer.Clear();
                    writeIndex = 0;
                    nextOffset = SlotSize;
                    frame = 1;
                }

            public:
                // Only the main thread reads material objects. The render thread receives owned snapshots.
                inline uint32_t Acquire(const Pitaya::Asset::Material* material)
                {
                    if (!material)
                        return 0;

                    auto* shader = material->Shader.Get();
                    if (!shader || !shader->ParamLayout.TotalBytes)
                        return 0;

                    auto& entry = entries[material->SortId];
                    if (entry.Frame == frame)
                        return entry.DrawOffset;

                    entry.Frame = frame;
                    const auto& layout = shader->ParamLayout;
                    auto& block = entry.Params;
                    const bool reset = block.Data.size() != layout.TotalBytes || entry.Shader != shader->ShaderHandle;
                    if (reset)
                    {
                        if (block.Offset && RangeSize(block.Data.size()) != RangeSize(layout.TotalBytes))
                        {
                            RetireBlock(block);
                            block.Offset = 0;
                        }
                        InitializeBlock(block, layout);
                        entry.Shader = shader->ShaderHandle;
                    }

                    // Compare once per visible material, including texture generations and public parameter edits.
                    const bool changed = Capture(block, material, layout);
                    if (layout.IsStandard && !block.HasTexture)
                    {
                        entry.DrawOffset = 0;
                        return 0;
                    }

                    if (!block.Offset)
                        block.Offset = Allocate(RangeSize(layout.TotalBytes));

                    if (reset || changed || !entry.DrawOffset)
                        Stage(block);

                    entry.DrawOffset = block.Offset;
                    return entry.DrawOffset;
                }
                inline void Retire(uint32_t materialId)
                {
                    auto it = entries.find(materialId);
                    if (it == entries.end())
                        return;

                    RetireBlock(it->second.Params);
                    entries.erase(it);
                }

            public:
                // The render thread has consumed the previous snapshot before this buffer is reused.
                inline void Commit()
                {
                    writeIndex = 1 - writeIndex;
                    buffers[writeIndex].Clear();

                    for (const auto& range : retired)
                        freeRanges.push_back(range);

                    retired.clear();
                    ++frame;
                }
                inline UploadBuffer& GetUpdates() noexcept
                {
                    return buffers[1 - writeIndex];
                }

            private:
                inline void Stage(const Block& block)
                {
                    auto& buffer = buffers[writeIndex];
                    buffer.Updates.push_back({ block.Offset, static_cast<uint32_t>(block.Data.size()),
                        buffer.Data.size(), buffer.TextureOffsets.size(), static_cast<uint32_t>(block.TextureOffsets.size()) });
                    buffer.Data.insert(buffer.Data.end(), block.Data.begin(), block.Data.end());
                    buffer.TextureOffsets.insert(buffer.TextureOffsets.end(), block.TextureOffsets.begin(), block.TextureOffsets.end());
                }
                inline uint32_t Allocate(uint32_t size)
                {
                    for (size_t i = freeRanges.size(); i > 0; --i)
                    {
                        auto& range = freeRanges[i - 1];
                        if (range.Size != size)
                            continue;

                        const auto offset = range.Offset;
                        range = freeRanges.back();
                        freeRanges.pop_back();
                        return offset;
                    }

                    if (size > UINT32_MAX - nextOffset)
                        throw std::length_error("Material buffer offset overflow.");

                    const auto offset = nextOffset;
                    nextOffset += size;
                    return offset;
                }
                inline void RetireBlock(const Block& block)
                {
                    if (block.Offset)
                        retired.push_back({ block.Offset, RangeSize(block.Data.size()) });
                }

            private:
                static inline uint32_t RangeSize(size_t bytes)
                {
                    const size_t size = (bytes + SlotSize - 1) / SlotSize * SlotSize;
                    if (size > UINT32_MAX)
                        throw std::length_error("Material block is too large.");

                    return static_cast<uint32_t>(size);
                }
                static inline void InitializeBlock(Block& block, const Pitaya::Asset::MaterialParamLayout& layout)
                {
                    block.Data.assign(layout.TotalBytes, std::byte{});
                    block.TextureOffsets.clear();
                    for (const auto& slot : layout.Slots)
                    {
                        PITAYA_CHECK(slot.Offset <= layout.TotalBytes && slot.Size <= layout.TotalBytes - slot.Offset)
                        if (slot.Type == Pitaya::Asset::ParamType::Texture)
                            block.TextureOffsets.push_back(slot.Offset);
                    }
                }
                static inline bool Capture(Block& block, const Pitaya::Asset::Material* material, const Pitaya::Asset::MaterialParamLayout& layout)
                {
                    bool changed = false;
                    block.HasTexture = false;
                    const auto write = [&](const Pitaya::Asset::ParamSlot& slot, const auto& value)
                    {
                        auto* destination = block.Data.data() + slot.Offset;
                        PITAYA_CHECK(slot.Size == sizeof(value))
                        if (std::memcmp(destination, &value, sizeof(value)) != 0)
                        {
                            std::memcpy(destination, &value, sizeof(value));
                            changed = true;
                        }
                    };

                    for (const auto& slot : layout.Slots)
                    {
                        switch (slot.Type)
                        {
                            case Pitaya::Asset::ParamType::Vector:
                                write(slot, slot.Index < material->VectorParams.size() ? material->VectorParams[slot.Index] : slot.DefaultValue);
                                break;

                            case Pitaya::Asset::ParamType::Float:
                                write(slot, slot.Index < material->FloatParams.size() ? material->FloatParams[slot.Index] : slot.DefaultValue.x);
                                break;

                            case Pitaya::Asset::ParamType::Texture:
                                write(slot, ResolveTexture(block, material, slot));
                                break;

                            default:
                                break;
                        }
                    }
                    return changed;
                }
                static inline Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle ResolveTexture(Block& block, const Pitaya::Asset::Material* material, const Pitaya::Asset::ParamSlot& slot)
                {
                    Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle handle;
                    if (const auto* texture = material->ResolveTexture(slot))
                        handle = texture->Texture2DHandle;

                    if (handle)
                        block.HasTexture = true;

                    return handle;
                }

            private:
                uint64_t frame = 1;
                uint32_t writeIndex = 0;
                uint32_t nextOffset = SlotSize;
                std::array<UploadBuffer, 2> buffers;
                eastl::vector<Range> freeRanges;
                eastl::vector<Range> retired;
                eastl::unordered_map<uint32_t, Entry> entries;
            };

        private:
            struct Submission
            {
                Fence CompletionFence;
                eastl::vector<ResourceHandles> Retired;
                eastl::fixed_vector<Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle, 3> Atlases;
                Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle MaterialBuffer;
            };

        public:
            inline void BeginSubmission(Renderer* renderer)
            {
                // Only block when the GPU is still using the slot we are about to recycle.
                Collect(renderer, submissions[current], true);
            }
            inline void EndSubmission(Renderer* renderer)
            {
                submissions[current].CompletionFence = renderer->InsertFence();
                current = (current + 1) % submissions.size();
            }
            inline bool CollectSubmissions(Renderer* renderer, bool drain)
            {
                bool pending = false;
                for (auto& submission : submissions)
                {
                    Collect(renderer, submission, drain);
                    pending |= static_cast<bool>(submission.CompletionFence);
                }
                return pending;
            }
            inline void RetireAtlas(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle handle)
            {
                submissions[current].Atlases.push_back(handle);
            }
            inline void RetireMaterialBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle handle)
            {
                submissions[current].MaterialBuffer = handle;
            }

        public:
            // Submit, HasPendingCommands and AcquireCommands share the renderer's submission lock.
            inline void Submit(eastl::vector<ResourceCommand>& commands)
            {
                if (commands.empty())
                    return;

                if (pendingCommands.empty())
                {
                    pendingCommands.swap(commands);
                    return;
                }

                // Preserve submission order while the render thread is still consuming an earlier slice.
                for (auto& command : commands)
                    pendingCommands.push_back(std::move(command));
                commands.clear();
            }
            inline bool HasPendingCommands() const noexcept
            {
                return !activeCommands.empty() || !pendingCommands.empty();
            }
            inline void AcquireCommands()
            {
                if (activeCommands.empty() && !pendingCommands.empty())
                    activeCommands.swap(pendingCommands);
            }
            inline std::chrono::steady_clock::time_point GetNextUploadTime() const noexcept
            {
                return nextUploadTime;
            }

        public:
            // Only the render thread consumes active commands, outside the submission lock.
            inline void Execute(Renderer* renderer, bool drain)
            {
                if (activeCommands.empty())
                    return;

                const auto start = std::chrono::steady_clock::now();
                nextUploadTime = start + IdleInterval;
                size_t count = 0;
                do
                {
                    auto& command = activeCommands[commandCursor];
                    ExecuteCommand(renderer, command);
                    // Release decoded pixels and mesh data even if the next slice runs several frames later.
                    command.Data.emplace<std::monostate>();
                    ++commandCursor;
                    ++count;
                } while (commandCursor < activeCommands.size() &&
                    (drain || (count < MaxCommandsPerSlice && std::chrono::steady_clock::now() - start < UploadBudget)));

                if (commandCursor == activeCommands.size())
                {
                    activeCommands.clear();
                    commandCursor = 0;
                }
            }
            inline void TakeResults(std::queue<ResourceResult>& out)
            {
                results.PopAll(out);
            }
            inline void Clear()
            {
                materialPool.Clear();
                pendingCommands.clear();
                activeCommands.clear();
                commandCursor = 0;
                results.PopAll();
                nextUploadTime = {};
            }
            inline void Reserve()
            {
                materialPool.Reserve();
                for (auto& submission : submissions)
                    submission.Retired.reserve(32);
                pendingCommands.reserve(64);
                activeCommands.reserve(64);
            }
            inline MaterialPool& GetMaterialPool() noexcept
            {
                return materialPool;
            }

        private:
            inline void ExecuteCommand(Renderer* renderer, ResourceCommand& command)
            {
                if (const auto* resources = std::get_if<ResourceHandles>(&command.Data))
                {
                    submissions[current].Retired.push_back(*resources);
                    return;
                }

                ResourceResult result{ command.Id, command.Revision, command.Type };
                result.Success = std::visit([&]<typename T>(T & data) -> bool
                {
                    if constexpr (std::is_same_v<T, Pitaya::Import::Texture2DImportResult> || std::is_same_v<T, Pitaya::Import::TextureCubemapImportResult>)
                        return command.Type == ResourceType::Texture && Upload(data, result.Handles);
                    else if constexpr (std::is_same_v<T, Pitaya::Import::ShaderImportResult>)
                        return command.Type == ResourceType::Shader && Upload(data, result.Handles);
                    else if constexpr (std::is_same_v<T, Pitaya::Import::StaticMeshImportResult> || std::is_same_v<T, Pitaya::Import::SkinnedMeshImportResult>)
                        return command.Type == ResourceType::Mesh && UploadMesh(data, result.Handles);
                    else if constexpr (std::is_same_v<T, Pitaya::Import::RenderTargetImportResult>)
                        return command.Type == ResourceType::RenderTarget && Upload(data, result.Handles);
                    else if constexpr (std::is_same_v<T, Pitaya::Import::SkyBoxImportResult>)
                        return command.Type == ResourceType::SkyBox && Upload(renderer, data, result.Handles);
                    else
                        return false;
                }, command.Data);

                if (!result.Success)
                {
                    submissions[current].Retired.push_back(result.Handles);
                    result.Handles = {};
                }
                results.Push(std::move(result));
            }

        private:
            static inline void Collect(Renderer* renderer, Submission& submission, bool wait)
            {
                if (!submission.CompletionFence || !renderer->WaitFence(submission.CompletionFence, wait))
                    return;

                submission.CompletionFence = {};
                for (const auto& handles : submission.Retired)
                    DestroyResources(handles);
                submission.Retired.clear();

                for (const auto handle : submission.Atlases)
                {
                    PITAYA_CHECK(Pitaya::Graphic::DestroyTexture2DArray(handle))
                }
                submission.Atlases.clear();
                if (submission.MaterialBuffer)
                {
                    PITAYA_CHECK(Pitaya::Graphic::DestroyShaderStorageBuffer(submission.MaterialBuffer))
                    submission.MaterialBuffer = {};
                }
            }
            static inline void DestroyResources(const ResourceHandles& handles)
            {
                if (handles.VertexArrayHandle) { Pitaya::Graphic::DestroyVertexArray(handles.VertexArrayHandle); }
                if (handles.VertexBufferHandle) { Pitaya::Graphic::DestroyVertexBuffer(handles.VertexBufferHandle); }
                if (handles.IndexBufferHandle) { Pitaya::Graphic::DestroyIndexBuffer(handles.IndexBufferHandle); }
                if (handles.ShaderHandle) { Pitaya::Graphic::DestroyShader(handles.ShaderHandle); }
                if (handles.Texture2DHandle) { Pitaya::Graphic::DestroyTexture2D(handles.Texture2DHandle); }
                if (handles.TextureCubemapHandle) { Pitaya::Graphic::DestroyTextureCubemap(handles.TextureCubemapHandle); }
                if (handles.SceneFrameBufferHandle) { Pitaya::Graphic::DestroyFrameBuffer(handles.SceneFrameBufferHandle); }
                for (const auto handle : handles.PingPongFrameBufferHandles) if (handle) { Pitaya::Graphic::DestroyFrameBuffer(handle); }
                if (handles.FinalFrameBufferHandle) { Pitaya::Graphic::DestroyFrameBuffer(handles.FinalFrameBufferHandle); }
                if (handles.EquirectHandle) { Pitaya::Graphic::DestroyTexture2D(handles.EquirectHandle); }
                if (handles.EnvCubemapHandle) { Pitaya::Graphic::DestroyTextureCubemap(handles.EnvCubemapHandle); }
                if (handles.IrradianceHandle) { Pitaya::Graphic::DestroyTextureCubemap(handles.IrradianceHandle); }
                if (handles.PrefilteredHandle) { Pitaya::Graphic::DestroyTextureCubemap(handles.PrefilteredHandle); }
            }
            static inline bool ValidPixels(int width, int height, size_t bytes, Pitaya::Asset::TextureUsage usage)
            {
                // The upload source for HDR is RGBA32F, regardless of storage precision on the device.
                const size_t stride = usage == Pitaya::Asset::TextureUsage::HDR ? 4 * sizeof(float) : 4;
                return width > 0 && height > 0 && bytes % stride == 0 &&
                    static_cast<uint64_t>(width) * height == bytes / stride;
            }
            static inline bool Upload(const Pitaya::Import::Texture2DImportResult& data, ResourceHandles& handles)
            {
                const auto format = Pitaya::Asset::TextureUsageToPixelFormat(data.Usage);
                if (format == Pitaya::Graphic::PixelFormat::Invalid || !ValidPixels(data.Width, data.Height, data.Data.size(), data.Usage))
                    return false;

                handles.Texture2DHandle = Pitaya::Graphic::CreateTexture2D(data.Data.data(), data.Width, data.Height,
                    format, data.IsGenerateMipmap, data.isNearest, data.AddressMode);
                return static_cast<bool>(handles.Texture2DHandle);
            }
            static inline bool Upload(const Pitaya::Import::TextureCubemapImportResult& data, ResourceHandles& handles)
            {
                const auto format = Pitaya::Asset::TextureUsageToPixelFormat(data.Usage);
                if (format == Pitaya::Graphic::PixelFormat::Invalid)
                    return false;

                const void* faces[6];
                for (size_t i = 0; i < data.Data.size(); ++i)
                {
                    if (data.Width[i] != data.Width[0] || data.Height[i] != data.Width[0] ||
                        !ValidPixels(data.Width[i], data.Height[i], data.Data[i].size(), data.Usage))
                        return false;

                    faces[i] = data.Data[i].data();
                }
                handles.TextureCubemapHandle = Pitaya::Graphic::CreateTextureCubemap(faces, data.Width.data(), data.Height.data(),
                    format, data.IsGenerateMipmap, data.isNearest);
                return static_cast<bool>(handles.TextureCubemapHandle);
            }
            static inline bool Upload(const Pitaya::Import::ShaderImportResult& data, ResourceHandles& handles)
            {
                if (data.VertexSource.empty() || data.FragmentSource.empty())
                    return false;

                if (data.Type == Pitaya::Graphic::Shader::VF)
                {
                    handles.ShaderHandle = Pitaya::Graphic::CreateShader(data.VertexSource.c_str(), data.VertexSource.size(),
                        data.FragmentSource.c_str(), data.FragmentSource.size());
                }
                else if (data.Type == Pitaya::Graphic::Shader::VFG && !data.GeometrySource.empty())
                {
                    handles.ShaderHandle = Pitaya::Graphic::CreateShader(data.VertexSource.c_str(), data.VertexSource.size(),
                        data.FragmentSource.c_str(), data.FragmentSource.size(), data.GeometrySource.c_str(), data.GeometrySource.size());
                }
                return static_cast<bool>(handles.ShaderHandle);
            }
            template<typename MeshData>
            static inline bool UploadMesh(MeshData& data, ResourceHandles& handles)
            {
                const auto stride = data.VertexLayout.GetStride();
                if (data.Vertices.empty() || data.Indices.empty() || !stride ||
                    data.Vertices.size() > UINT32_MAX / sizeof(float) || data.Indices.size() > UINT32_MAX / sizeof(uint32_t))
                    return false;

                const auto bytes = static_cast<uint32_t>(data.Vertices.size() * sizeof(float));
                if (bytes % stride != 0)
                    return false;

                handles.VertexArrayHandle = Pitaya::Graphic::CreateVertexArray();
                if (!handles.VertexArrayHandle)
                    return false;

                handles.VertexBufferHandle = Pitaya::Graphic::CreateVertexBuffer(data.Vertices.data(), bytes, std::move(data.VertexLayout));
                if (!handles.VertexBufferHandle)
                    return false;

                handles.IndexBufferHandle = Pitaya::Graphic::CreateIndexBuffer(data.Indices.data(), static_cast<uint32_t>(data.Indices.size()));
                return handles.IndexBufferHandle && Pitaya::Graphic::LinkVertexArray(
                    handles.VertexArrayHandle, handles.VertexBufferHandle, handles.IndexBufferHandle);
            }
            static inline bool ValidFrameBuffer(const Pitaya::Graphic::FrameBufferSpecification& spec)
            {
                return spec.Width && spec.Height && spec.Samples && spec.Width <= INT32_MAX &&
                    spec.Height <= INT32_MAX && spec.Samples <= INT32_MAX &&
                    spec.ColorFormat < Pitaya::Graphic::PixelFormat::Invalid && !Pitaya::Graphic::PixelFormatIsDepth(spec.ColorFormat) &&
                    (spec.DepthFormat == Pitaya::Graphic::PixelFormat::Invalid || Pitaya::Graphic::PixelFormatIsDepth(spec.DepthFormat));
            }
            static inline bool Upload(const Pitaya::Import::RenderTargetImportResult& data, ResourceHandles& handles)
            {
                if (!ValidFrameBuffer(data.SceneFrameBufferSpecification) ||
                    !ValidFrameBuffer(data.PingPongFrameBufferSpecification) || !ValidFrameBuffer(data.FinalFrameBufferSpecification))
                    return false;

                handles.SceneFrameBufferHandle = Pitaya::Graphic::CreateFrameBuffer(data.SceneFrameBufferSpecification);
                if (!handles.SceneFrameBufferHandle)
                    return false;

                for (auto& handle : handles.PingPongFrameBufferHandles)
                {
                    handle = Pitaya::Graphic::CreateFrameBuffer(data.PingPongFrameBufferSpecification);
                    if (!handle)
                        return false;
                }
                handles.FinalFrameBufferHandle = Pitaya::Graphic::CreateFrameBuffer(data.FinalFrameBufferSpecification);
                return static_cast<bool>(handles.FinalFrameBufferHandle);
            }
            static inline bool Upload(Renderer* renderer, const Pitaya::Import::SkyBoxImportResult& data, ResourceHandles& handles)
            {
                if (!ValidPixels(data.Width, data.Height, data.Data.size() * sizeof(float), Pitaya::Asset::TextureUsage::HDR))
                    return false;

                handles.EquirectHandle = Pitaya::Graphic::CreateTexture2D(data.Data.data(), data.Width, data.Height,
                    Pitaya::Graphic::PixelFormat::RGBA16F, false, false);
                if (!handles.EquirectHandle)
                    return false;

                handles.EnvCubemapHandle = Pitaya::Graphic::CreateEmptyTextureCubemap(512, 10, Pitaya::Graphic::PixelFormat::RGBA16F);
                if (!handles.EnvCubemapHandle)
                    return false;

                handles.IrradianceHandle = Pitaya::Graphic::CreateEmptyTextureCubemap(32, 1, Pitaya::Graphic::PixelFormat::RGBA16F);
                if (!handles.IrradianceHandle)
                    return false;

                handles.PrefilteredHandle = Pitaya::Graphic::CreateEmptyTextureCubemap(256, 6, Pitaya::Graphic::PixelFormat::RGBA16F);
                return handles.PrefilteredHandle &&
                    renderer->Bake({ handles.EquirectHandle, handles.EnvCubemapHandle, handles.IrradianceHandle, handles.PrefilteredHandle });
            }

        public:
            // The render thread owns these slots. A submission includes both drawing and uploads.
            inline static constexpr std::chrono::milliseconds IdleInterval{16};

        private:
            inline static constexpr uint32_t MaxSubmissions = 4;
            inline static constexpr size_t MaxCommandsPerSlice = 5;
            inline static constexpr std::chrono::milliseconds UploadBudget{2};

        private:
            size_t current = 0;
            size_t commandCursor = 0;
            std::array<Submission, MaxSubmissions> submissions;
            std::chrono::steady_clock::time_point nextUploadTime;
            eastl::vector<ResourceCommand> pendingCommands;
            eastl::vector<ResourceCommand> activeCommands;
            Pitaya::Core::ThreadSafeQueue<ResourceResult> results;
            Pitaya::Render::Renderer::ResourceDispatcher::MaterialPool materialPool;
        };

    private:
        Renderer() = default;
        ~Renderer() = default;

    public:
        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;
        Renderer(Renderer&&) = delete;
        Renderer& operator=(Renderer&&) = delete;

    private:
        inline bool Initialize()
        {
            renderPacket.Reserve();
            resourceDispatcher.Reserve();
            return true;
        }
        inline void Release()
        {
            renderPacket.Clear();
            resourceDispatcher.Clear();
        }
        inline bool Startup(void* nativeWindow)
        {
            // Prepare the editor's main-thread state before the render thread can access it.
            if (!INVOKE_PRERENDERERSTARTUP_HOOK(nativeWindow))
                return false;

            isRunning = true;
            renderReady = false;
            renderThread = Pitaya::Thread::RegisterThread(Pitaya::Thread::ThreadType::Render, "Render",
                &Pitaya::Render::Renderer::RenderThreadEntry, this, nativeWindow);
            if (renderThread == Pitaya::Core::Thread::Identifier::Invalid)
                throw std::runtime_error("Render Thread Register Fail!");

            std::unique_lock lock(mutex);
            cond.wait(lock, [this] { return renderReady || !isRunning; });
            return renderReady;
        }
        inline void Shutdown() noexcept
        {
            {
                std::scoped_lock lock(mutex);
                isRunning = false;
            }
            if (renderThread != Pitaya::Core::Thread::Identifier::Invalid)
            {
                cond.notify_all();
                Pitaya::Thread::JoinThread(renderThread);
                renderThread = Pitaya::Core::Thread::Identifier::Invalid;
            }

            INVOKE_POSTRENDERERSHUTDOWN_HOOK
        }

    private:
        bool InitializeRenderContext(void* nativeWindow);
        void ReleaseRenderContext();

    private:
        inline bool InitializeRenderResources(void* nativeWindow)
        {
            // Build the render kit only after binding the context to this thread.
            const bool contextInitialized = InitializeRenderContext(nativeWindow);
            if (contextInitialized)
                renderKit.Build(Pitaya::Core::PassKey<Pitaya::Render::Renderer>(), this);

            // Let the editor finish setup with the final framebuffer before reporting readiness.
            const bool ready = contextInitialized && INVOKE_POSTRENDERCONTEXTINITIALIZED_HOOK(renderKit.MainDisplayRenderTarget.FinalFrameBufferHandle);

            // Wake Startup() on both success and failure.
            {
                std::scoped_lock lock(mutex);
                renderReady = ready;
                isRunning = ready;
            }
            cond.notify_one();

            if (!ready && contextInitialized)
                ReleaseRenderResources();

            return ready;
        }
        inline void ReleaseRenderResources() noexcept
        {
            // Finish the last upload slice, including any work submitted without a draw packet.
            resourceDispatcher.CollectSubmissions(this, true);

            // The editor may have created resources even if its initialization failed.
            INVOKE_PRERENDERCONTEXTRELEASE_HOOK

			// Destroy all GPU resources before releasing the render context.
            Pitaya::Graphic::DestroyAllGPUResource();

			// Release the render kit and its fallback resources before releasing the context.
            ReleaseRenderContext();
        }

    private:
        inline void RenderThread(void* nativeWindow)
        {
            // Initialize the render context and resources on this thread.
            if (!InitializeRenderResources(nativeWindow))
                return;

            // render thread loop
            while (true)
            {
                // Poll outside the submission lock, even when rendering is paused or minimized.
                const bool inFlight = resourceDispatcher.CollectSubmissions(this, false);

                // Keep a local copy of the frame and shutdown flags for use outside the lock.
                bool drawFrame = false;
                bool stopping = false;
                {
                    std::unique_lock lock(mutex);
                    const auto hasWork = [this] { return framePending || !isRunning || resourceDispatcher.HasPendingCommands(); };
                    if (inFlight)
                    {
                        if (!cond.wait_for(lock, ResourceDispatcher::IdleInterval, hasWork))
                            continue;
                    }
                    else
                    {
                        cond.wait(lock, hasWork);
                    }

                    // A sleeping or minimized player still advances uploads, at most one slice per idle interval.
                    const auto nextIdleSlice = resourceDispatcher.GetNextUploadTime();
                    if (!framePending && isRunning && std::chrono::steady_clock::now() < nextIdleSlice)
                        cond.wait_until(lock, nextIdleSlice, [this] { return framePending || !isRunning; });

                    // On shutdown, finish the pending frame and drain resource commands before exiting.
                    drawFrame = framePending;
                    stopping = !isRunning;
                    if (stopping && !drawFrame && !resourceDispatcher.HasPendingCommands())
                        break;

                    // Take the next batch under the lock only when the active batch is empty.
                    resourceDispatcher.AcquireCommands();
                }

                resourceDispatcher.BeginSubmission(this);
                // A release in this batch may target handles used by the last submitted frame.
                if (drawFrame)
                {
                    NewRenderFrame();
                    renderPacket.ParseCommand(this);
                    SwapBuffer();

                    // All CPU reads of the packet and editor draw data have finished.
                    {
                        std::scoped_lock lock(mutex);
                        framePending = false;
                    }
                    cond.notify_one();
                }

                // Process one slice outside the lock, or drain the active batch during shutdown.
                resourceDispatcher.Execute(this, stopping);
                resourceDispatcher.EndSubmission(this);
            }

            // Release GPU resources before the render thread exits.
            ReleaseRenderResources();
        }

    private:
        void NewRenderFrame();
        void SwapBuffer() const;

    private:
        Fence InsertFence() const;
        bool WaitFence(const Fence& fence, bool wait) const;

    private:
        void ExecuteCommand(const Pitaya::Render::BeginPassCommand*) const;
        void ExecuteCommand(const Pitaya::Render::InstancedDrawCommand*) const;
        void ExecuteCommand(const Pitaya::Render::PostProcessCommand*) const;
        void ExecuteCommand(const Pitaya::Render::BlitToScreenCommand*) const;
        void ExecuteCommand(const Pitaya::Render::BeginShadowPassCommand*) const;
        void ExecuteCommand(const Pitaya::Render::DrawSkyboxCommand*) const;

    private:
        bool Bake(const Pitaya::Render::IBLBakeInput&) const;
        bool Bake(const Pitaya::Render::BRDFLUTBakeInput&) const;

    public:
        inline void SubmitResources(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, eastl::vector<ResourceCommand>& commands, eastl::vector<uint32_t>& retiredMaterials)
        {
            for (const auto id : retiredMaterials)
                resourceDispatcher.GetMaterialPool().Retire(id);
            retiredMaterials.clear();

            if (commands.empty())
                return;

            {
                std::scoped_lock lock(mutex);
                resourceDispatcher.Submit(commands);
            }
            cond.notify_one();
        }
        inline void TakeResourceResults(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, std::queue<ResourceResult>& out)
        {
            resourceDispatcher.TakeResults(out);
        }

    public:
        inline void BeginRenderFrame(Pitaya::Core::PassKey<RenderPipeline>)
        {
            renderPacket.GetWriteBuffer().Clear();
            INVOKE_POSTRENDERERBEGINRENDERFRAME_HOOK
        }
        inline void SubmitSceneEnv(Pitaya::Core::PassKey<RenderPipeline>, const SceneEnv& env)
        {
            auto& setup = renderPacket.GetWriteBuffer().SceneInfoSetup;
            setup.AmbientColor = glm::vec4(env.AmbientColor, 1.0f);
            setup.BRDFLUTHandle = renderKit.IBL.BRDFLUTHandle;
            setup.DeltaTime = Pitaya::Time::delta();
            if (env.SkyBox)
            {
                setup.EnvCubemapHandle = env.SkyBox->EnvCubemapHandle;
                setup.IrradianceHandle = env.SkyBox->IrradianceHandle;
                setup.PrefilteredHandle = env.SkyBox->PrefilteredHandle;
            }
            else
            {
                setup.EnvCubemapHandle = Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle::Invalid;
                setup.IrradianceHandle = Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle::Invalid;
                setup.PrefilteredHandle = Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle::Invalid;
            }
        }
        inline void SubmitLightShadow(Pitaya::Core::PassKey<RenderPipeline>, const LightShadowSetup& setup)
        {
            // Find the number of layers required by each shadow atlas.
            uint32_t maxCSMLayer = 0, maxSpotLayer = 0, maxPointLayer = 0;
            for (const auto& s : setup.Slices)
            {
                uint32_t endLayer = s.LayerOffset + s.MatrixCount;
                switch (s.LightType)
                {
                    case 0: maxCSMLayer = std::max(maxCSMLayer, endLayer);   break;
                    case 2: maxSpotLayer = std::max(maxSpotLayer, endLayer);  break;
                    case 1: maxPointLayer = std::max(maxPointLayer, endLayer); break;
                }
            }
            renderPacket.GetWriteBuffer().RequiredCSMLayers = maxCSMLayer;
            renderPacket.GetWriteBuffer().RequiredSpotLayers = maxSpotLayer;
            renderPacket.GetWriteBuffer().RequiredPointLayers = maxPointLayer;

            // Pack the shadow data into the SSBO upload buffer.
            // Header | CascadeSplit[] | SliceGPU[] | mat4[]
            size_t headerSize = sizeof(Pitaya::Render::ShadowSSBOHeader);
            size_t splitsSize = setup.CascadeSplits.size() * sizeof(Pitaya::Render::CascadeSplitInfo);
            size_t slicesSize = setup.Slices.size() * sizeof(Pitaya::Render::ShadowSliceGPU);
            size_t matricesSize = setup.Matrices.size() * sizeof(glm::mat4);
            size_t totalSize = headerSize + splitsSize + slicesSize + matricesSize;

            if (totalSize > 0)
            {
                auto& shadowData = renderPacket.GetWriteBuffer().ShadowSSBOData;
                shadowData.resize(totalSize);

                Pitaya::Render::ShadowSSBOHeader header{};
                header.DirectionalLightCount = setup.DirCount;
                header.SpotLightCount = setup.SpotCount;
                header.PointLightCount = setup.PointCount;
                header.TotalMatrixCount = static_cast<uint32_t>(setup.Matrices.size());
                header.CascadeSplitCount = static_cast<uint32_t>(setup.CascadeSplits.size());
                header.ShadowSliceCount = static_cast<uint32_t>(setup.Slices.size());
                std::memcpy(shadowData.data(), &header, headerSize);

                if (splitsSize > 0)
                {
                    std::memcpy(shadowData.data() + headerSize, setup.CascadeSplits.data(), splitsSize);
                }

                auto* sliceData = shadowData.data() + headerSize + splitsSize;
                for (const auto& slice : setup.Slices)
                {
                    const Pitaya::Render::ShadowSliceGPU gpuSlice{ slice.MatrixOffset, slice.LayerOffset, slice.LightType, 0 };
                    std::memcpy(sliceData, &gpuSlice, sizeof(gpuSlice));
                    sliceData += sizeof(gpuSlice);
                }

                if (matricesSize > 0)
                {
                    std::memcpy(shadowData.data() + headerSize + splitsSize + slicesSize, setup.Matrices.data(), matricesSize);
                }
            }
        }
        inline void BeginShadowPass(Pitaya::Core::PassKey<RenderPipeline>, const ShadowPassSetup& setup)
        {
            Pitaya::Render::BeginShadowPassCommand cmd;
            cmd.LightType = setup.LightType;
            cmd.Layer = setup.Layer;
            cmd.ShadowViewProjection = setup.ShadowViewProjection;

            switch (setup.LightType)
            {
                case 0: cmd.Resolution = RenderKit::ShadowAtlas::CSMResolution;   break;
                case 2: cmd.Resolution = RenderKit::ShadowAtlas::SpotResolution;  break;
                case 1: cmd.Resolution = RenderKit::ShadowAtlas::PointResolution; break;
            }

            renderPacket.PushCommand(cmd);
        }
        inline void SubmitCastShadowItem(Pitaya::Core::PassKey<RenderPipeline>, const RenderItem& item)
        {
            if (!item.Mesh || item.SubMeshIndex >= item.Mesh->SubMeshs.size()) { return; }

            auto& subMesh = item.Mesh->SubMeshs[item.SubMeshIndex];

            Pitaya::Render::DrawCommand cmd;
            cmd.ModelMatrix = item.Model;
            cmd.VertexArrayHandle = item.Mesh->VertexArrayHandle;
            cmd.IndexCount = subMesh.IndexCount;
            cmd.BaseIndex = subMesh.BaseIndex;
            cmd.BaseVertex = subMesh.BaseVertex;
            cmd.BoneInverseMatrices = &item.Mesh->BoneInverseMatrices;

            bool hasBones = cmd.BoneInverseMatrices && !cmd.BoneInverseMatrices->empty();
            cmd.ShaderHandle = hasBones
                ? renderKit.Specific.DepthOnlySkinnedShaderHandle
                : renderKit.Specific.DepthOnlyStaticShaderHandle;

            cmd.MaterialId = 0;
            cmd.DepthTest = true;
            cmd.Blend = false;
            cmd.CullFace = true;
            cmd.SortKey = 0;

            renderPacket.EnqueueDrawCmd(std::move(cmd));
        }
        inline void EndShadowPass(Pitaya::Core::PassKey<RenderPipeline>)
        {
            // Shadow draws all have the same sort key.
            renderPacket.CompilePass(this, false);
        }
        inline void BeginPass(Pitaya::Core::PassKey<RenderPipeline>, const RenderPass& pass)
        {
            Pitaya::Render::BeginPassCommand beginPassCommand;
            beginPassCommand.CameraSnapshot = pass.CameraSnapshot;
            if (pass.RenderTarget)
            {
                beginPassCommand.SceneFrameBufferHandle = pass.RenderTarget->SceneFrameBufferHandle;
                beginPassCommand.ClearColor = pass.RenderTarget->ClearColor;
                beginPassCommand.Rect = { {0.0f, 0.0f}, { pass.RenderTarget->SceneFrameBufferSpecification.Width, pass.RenderTarget->SceneFrameBufferSpecification.Height } };
                beginPassCommand.ClearDepth = pass.RenderTarget->ClearDepth;
                beginPassCommand.ClearStencil = pass.RenderTarget->ClearStencil;
            }
            else
            {
                Pitaya::Graphic::FrameBufferSpecification mainSceneSpec = Pitaya::Config::GetMainSceneSpec();
                beginPassCommand.SceneFrameBufferHandle = renderKit.MainDisplayRenderTarget.SceneFrameBufferHandle;
                beginPassCommand.ClearColor = Pitaya::Core::Color::SkyBlue;
                beginPassCommand.Rect = { {0.0f, 0.0f}, { mainSceneSpec.Width, mainSceneSpec.Height } };
                beginPassCommand.ClearDepth = true;
                beginPassCommand.ClearStencil = true;
            }
            size_t currentTotal = renderPacket.GetWriteBuffer().Lights.size();
            beginPassCommand.LightCount = pass.LightCount;
            beginPassCommand.LightDataOffset = (currentTotal >= pass.LightCount)
                ? static_cast<uint32_t>(currentTotal - pass.LightCount) : 0;
            renderPacket.PushCommand(beginPassCommand);
        }
        inline void SubmitDrawSkybox(Pitaya::Core::PassKey<RenderPipeline>)
        {
            DrawSkyboxCommand cmd;
            renderPacket.PushCommand(cmd);
        }
        inline void Submit(Pitaya::Core::PassKey<RenderPipeline>, const RenderItem& item)
        {
            auto* mesh = item.Mesh;
            auto* material = item.Material;
            uint32_t submeshIndex = item.SubMeshIndex;

            Pitaya::Render::DrawCommand cmd;
            cmd.ReceiveShadow = item.ReceiveShadow;
            cmd.ModelMatrix = item.Model;
            if (mesh && mesh->VertexArrayHandle != Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle::Invalid &&
                submeshIndex < mesh->SubMeshs.size())
            {
                cmd.VertexArrayHandle = mesh->VertexArrayHandle;
                cmd.IndexCount = mesh->SubMeshs[submeshIndex].IndexCount;
                cmd.BaseIndex = mesh->SubMeshs[submeshIndex].BaseIndex;
                cmd.BaseVertex = mesh->SubMeshs[submeshIndex].BaseVertex;
                cmd.BoneInverseMatrices = &mesh->BoneInverseMatrices;
            }
            else
            {
                // Use the fallback cube if the mesh or submesh is unavailable.
                cmd.VertexArrayHandle = renderKit.Fallback.VAOHandle;
                cmd.IndexCount = 36;
                cmd.BaseIndex = 0;
                cmd.BaseVertex = 0;
                cmd.BoneInverseMatrices = nullptr;	// The fallback cube has no bones.
            }

            auto GenerateSortKey =	//[Queue][Order][Shader][Material][Mesh][Depth]
                [](RenderQueue renderQueue, int32_t drawOrder, uint32_t shaderID, uint32_t materialID, uint32_t meshID, float depth) -> uint64_t
                {
                    constexpr const uint64_t MaxSortKey = 0xFFFFFFFFFFFFFFFF;
                    constexpr const uint64_t MinSortKey = 0;

                    constexpr const uint64_t RENDER_QUEUE_SHIFT = 60;
                    constexpr const uint64_t DRAW_ORDER_SHIFT = 52;
                    constexpr const uint64_t SHADER_ID_SHIFT = 42;
                    constexpr const uint64_t MATERIAL_ID_SHIFT = 30;
                    constexpr const uint64_t MESH_ID_SHIFT = 16;
                    constexpr const uint64_t DEPTH_SHIFT = 0;

                    uint64_t key = 0;

                    // Queue (Mask 0xF, 4 bits) 
                    key |= (static_cast<uint64_t>(renderQueue) & 0xF) << RENDER_QUEUE_SHIFT;

                    // DrawOrder (Mask 0xFF, 8 bits) 
                    uint32_t orderVal = static_cast<uint32_t>(drawOrder + 128);
                    key |= (static_cast<uint64_t>(orderVal) & 0xFF) << DRAW_ORDER_SHIFT;

                    // Shader (Mask 0x3FF -> 1023) 
                    key |= (static_cast<uint64_t>(shaderID) & 0x3FF) << SHADER_ID_SHIFT;     // 10 bits encode 1,024 shader IDs.

                    // Material (Mask 0xFFF -> 4095) 
                    key |= (static_cast<uint64_t>(materialID) & 0xFFF) << MATERIAL_ID_SHIFT;     // 12 bits encode 4,096 material IDs.

                    // Mesh (Mask 0x3FFF -> 16383) 
                    key |= (static_cast<uint64_t>(meshID) & 0x3FFF) << MESH_ID_SHIFT;   // 14 bits encode 16,384 mesh IDs.

                    // Depth (Mask 0xFFFF, 16 bits) 
                    float normalizedDepth = std::clamp((depth + 1.0f) * 0.5f, 0.0f, 1.0f);

                    uint32_t depthInt = (renderQueue <= RenderQueue::Geometry) ?
                        static_cast<uint32_t>(normalizedDepth * 0xFFFF) :           // Sort opaque geometry front to back for early depth rejection.
                        static_cast<uint32_t>((1.0f - normalizedDepth) * 0xFFFF);   // Sort transparent geometry back to front for blending.

                    key |= (static_cast<uint64_t>(depthInt) & 0xFFFF) << DEPTH_SHIFT;

                    return key;
                };

            if (material && material->Shader.IsReady() &&
                material->Shader->ShaderHandle != Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle::Invalid)
            {
                cmd.ShaderHandle = material->Shader->ShaderHandle;
                cmd.MaterialId = material->SortId;
                cmd.MaterialPtr = material;
                cmd.DepthTest = material->DepthTest;
                cmd.Blend = material->Blend;
                cmd.CullFace = material->CullFace;
                cmd.SortKey = GenerateSortKey(
                    material->RenderQueue,
                    material->DrawOrder,
                    cmd.ShaderHandle.Index(),
                    cmd.MaterialId,
                    (cmd.VertexArrayHandle.Index() << 8) + submeshIndex,
                    0);
            }
            else
            {
                cmd.ShaderHandle = renderKit.Fallback.ShaderHandle;
                cmd.MaterialId = 0;
                cmd.MaterialPtr = nullptr;
                cmd.DepthTest = true;
                cmd.Blend = false;
                cmd.CullFace = true;
                cmd.SortKey = GenerateSortKey(
                    Pitaya::Render::RenderQueue::Geometry,
                    0,
                    cmd.ShaderHandle.Index(),
                    0,
                    (cmd.VertexArrayHandle.Index() << 8) + submeshIndex,
                    0);
            }

            renderPacket.EnqueueDrawCmd(std::move(cmd));
        }
        inline void EndPass(Pitaya::Core::PassKey<RenderPipeline>)
        {
            renderPacket.CompilePass(this, true);
        }
        inline void SubmitPostProcess(Pitaya::Core::PassKey<RenderPipeline>, const RenderPass& pass, std::span<const PostProcessStep> steps)
        {
            bool firstPass = true;
            uint32_t pingpongIndex = 0;

            auto mainSceneSpec = Pitaya::Config::GetMainSceneSpec();
            auto sceneFboHandle = pass.RenderTarget ? pass.RenderTarget->SceneFrameBufferHandle : renderKit.MainDisplayRenderTarget.SceneFrameBufferHandle;
            auto finalFboHandle = pass.RenderTarget ? pass.RenderTarget->FinalFrameBufferHandle : renderKit.MainDisplayRenderTarget.FinalFrameBufferHandle;
            auto isMultisample = pass.RenderTarget ? pass.RenderTarget->SceneFrameBufferSpecification.Samples > 1 : mainSceneSpec.Samples > 1;
            auto size = pass.RenderTarget ? glm::uvec2(pass.RenderTarget->SceneFrameBufferSpecification.Width, pass.RenderTarget->SceneFrameBufferSpecification.Height) :
                glm::uvec2(mainSceneSpec.Width, mainSceneSpec.Height);
            auto currentReadFBOHandle = sceneFboHandle;

            // Alternate the intermediate framebuffers between post-processing passes.
            for (uint32_t i = 0; i < steps.size(); i++)
            {
                const auto& currentStep = steps[i];
                auto targetPingPongFboHandle = pass.RenderTarget ? pass.RenderTarget->PingPongFrameBufferHandles[pingpongIndex] : renderKit.MainDisplayRenderTarget.PingPongFrameBufferHandles[pingpongIndex];

                PostProcessCommand cmd;
                cmd.PostProcessStep = currentStep;
                switch (currentStep.Type)
                {
                    case Pitaya::Render::PostProcessType::Bilt:
                        cmd.ProcessShaderHandle = renderKit.PostProcessShader.BlitShaderHandle;
                        break;

                    case Pitaya::Render::PostProcessType::GammaCorrection:
                        cmd.ProcessShaderHandle = renderKit.PostProcessShader.GammaCorrectionShaderHandle;
                        break;

                    case Pitaya::Render::PostProcessType::ToneMapping:
                        cmd.ProcessShaderHandle = renderKit.PostProcessShader.ToneMappingShaderHandle;
                        break;

                    case Pitaya::Render::PostProcessType::Invalid:
                    default:
                        cmd.ProcessShaderHandle = renderKit.PostProcessShader.BlitShaderHandle;
                        break;
                }

                // Resolve MSAA before the first active pass samples the scene.
                if (firstPass && isMultisample)
                {
                    cmd.ResolveMSAA = true;
                    cmd.ResolveSize = size;
                    cmd.ResolveFrameBufferHandle = currentReadFBOHandle;
                }

                cmd.ReadFrameBufferHandle = currentReadFBOHandle;
                cmd.WriteFrameBufferHandle = (i == steps.size() - 1) ? finalFboHandle : targetPingPongFboHandle;
                renderPacket.PushCommand(cmd);

                // Read this pass's output in the next pass and switch the write target.
                currentReadFBOHandle = cmd.WriteFrameBufferHandle;
                pingpongIndex = 1 - pingpongIndex;
                firstPass = false;

#if defined(PITAYA_RENDER_TRACE)
                Pitaya::Core::Print(Pitaya::Core::Color::Purple, "Post Process Submitted: %s", Pitaya::Render::GetPostProcessTypeName(currentStep.Type));
#endif
            }

            // Blit directly to the final framebuffer when no post-processing pass ran.
            if (firstPass)
            {
                PostProcessCommand cmd;
                cmd.ProcessShaderHandle = renderKit.PostProcessShader.BlitShaderHandle;
                cmd.ReadFrameBufferHandle = currentReadFBOHandle;
                cmd.WriteFrameBufferHandle = finalFboHandle;

                if (isMultisample)
                {
                    cmd.ResolveMSAA = true;
                    cmd.ResolveSize = size;
                    cmd.ResolveFrameBufferHandle = currentReadFBOHandle;
                }

                renderPacket.PushCommand(cmd);
#if defined(PITAYA_RENDER_TRACE)
                Pitaya::Core::Print(Pitaya::Core::Color::Purple, "Post Process: Bypass - Direct Blit to Final (Resolve: %s)", isMultisample ? "True" : "False");
#endif
            }
        }
        inline void SubmitLight(Pitaya::Core::PassKey<RenderPipeline>, const LightInfo& light)
        {
            renderPacket.GetWriteBuffer().Lights.emplace_back(light);
        }
        inline void SubmitBlitToScreen(Pitaya::Core::PassKey<RenderPipeline>)
        {
            Pitaya::Render::BlitToScreenCommand blitToScreenCommand{ Pitaya::Window::GetWindowSize() };
            renderPacket.PushCommand(blitToScreenCommand);
        }
        inline void EndRenderFrame(Pitaya::Core::PassKey<RenderPipeline>)
        {
            INVOKE_PRERENDERERENDRENDERFRAME_HOOK

            // Swap the render buffers once the previous frame has retired.
            {
                std::unique_lock lock(mutex);
                // The render thread owns the read buffer until the frame has retired.
                cond.wait(lock, [this] { return !framePending || !isRunning; });
                if (!isRunning) { return; }
                renderPacket.SwapBuffer();
                framePending = renderPacket.IsRemain() || INVOKE_HASADDITIONALDRAWDATA_HOOK;
                if (framePending)
                    resourceDispatcher.GetMaterialPool().Commit();
            }

            // Wake the render thread.
            cond.notify_one();
        }

    private:
        inline static void RenderThreadEntry(void* renderer, void* nativeWindow)
        {
            static_cast<Pitaya::Render::Renderer*>(renderer)->RenderThread(nativeWindow);
        }

    private:
        bool isRunning = false;
        bool renderReady = false;
        bool framePending = false;

    private:
        std::mutex mutex;
        std::condition_variable cond;
        Pitaya::Core::Thread::Identifier renderThread;
        Pitaya::Core::Storage<sizeof(void*)> backendStorage;
        Pitaya::Render::Renderer::RenderKit renderKit;
        Pitaya::Render::Renderer::RenderPacket renderPacket;
        Pitaya::Render::Renderer::ResourceDispatcher resourceDispatcher;
    };
}
