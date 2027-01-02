#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>

#include<Context/Common/Module.h>
#include<Context/Context.h>

#include<Render/Common/PostProcessSetting.h>
#include<Render/Common/LightInfo.h>
#include<Render/Common/ShadowInfo.h>
#include<Render/Specific/RenderPass.h>
#include<Render/Specific/RenderItem.h>
#include<Render/Specific/SceneEnv.h>

#include<array>
#include<eastl/vector.h>
#include<glm.hpp>
#include<stdexcept>

namespace Pitaya::Render
{
    class RenderPipeline
    {
    public:
        struct Factory
        {
            friend class Pitaya::Engine::Module<RenderPipeline>;
        private:
            static RenderPipeline* Create()
            {
                return PITAYA_NEW(RenderPipeline);
            }
            static void Destroy(RenderPipeline* renderPipeline)
            {
                PITAYA_DELETE(renderPipeline);
            }
            static bool Initialize(RenderPipeline* renderPipeline)
            {
                return renderPipeline->Initialize();
            }
            static void Release(RenderPipeline* renderPipeline)
            {
                renderPipeline->Release();
            }
            static bool Startup(RenderPipeline*)
            {
                return true;
            }
            static void Shutdown(RenderPipeline*)
            {

            }
        };
        struct Callback
        {
            friend class Pitaya::Engine::Module<RenderPipeline>;
        private:
            static void OnCreateCompleted(RenderPipeline*) noexcept
            {

            }
            static void OnCreateFailed(RenderPipeline*) noexcept
            {

            }
            static void OnDestroyCompleted() noexcept
            {

            }
            static void OnDestroyFailed() noexcept
            {

            }
            static void OnInitializeCompleted(RenderPipeline*) noexcept
            {

            }
            static void OnInitializeFailed(RenderPipeline*) noexcept
            {

            }
            static void OnReleaseCompleted(RenderPipeline*) noexcept
            {

            }
            static void OnReleaseFailed(RenderPipeline*) noexcept
            {

            }
            static void OnStartupCompleted(RenderPipeline*) noexcept
            {

            }
            static void OnStartupFailed(RenderPipeline*) noexcept
            {

            }
            static void OnShutdownCompleted(RenderPipeline*) noexcept
            {

            }
            static void OnShutdownFailed(RenderPipeline*) noexcept
            {

            }
        };

    private:
        struct RenderGraph
        {
            eastl::vector<RenderPass> Passes;
            eastl::vector<PostProcessStep> PostProcessSteps;
            eastl::vector<RenderItem> Items;
            eastl::vector<LightInfo> Lights;
            eastl::vector<ShadowCasterSlice> ShadowSlices;
            eastl::vector<CascadeSplitInfo> CascadeSplits;
            eastl::vector<glm::mat4> ShadowMatrices;
            std::array<glm::vec3, 8> FrustumCorners = {};
            SceneEnv SceneEnv;
            uint32_t DirLightShadowCount = 0;
            uint32_t SpotLightShadowCount = 0;
            uint32_t PointLightShadowCount = 0;

            inline void Clear() noexcept
            {
                Passes.clear();
                PostProcessSteps.clear();
                Items.clear();
                Lights.clear();
                ShadowSlices.clear();
                CascadeSplits.clear();
                ShadowMatrices.clear();
                SceneEnv = { };
                DirLightShadowCount = 0;
                SpotLightShadowCount = 0;
                PointLightShadowCount = 0;
			}
            inline void Reserve()
            {
                Passes.reserve(10);
                PostProcessSteps.reserve(32);
                Items.reserve(5000);
                Lights.reserve(10);
                ShadowSlices.reserve(64);
                CascadeSplits.reserve(16);
                ShadowMatrices.reserve(256); 
			}
        };

    private:
        RenderPipeline() = default;
        ~RenderPipeline() = default;

    public:
        RenderPipeline(const RenderPipeline&) = delete;
        RenderPipeline& operator=(const RenderPipeline&) = delete;
        RenderPipeline(RenderPipeline&&) = delete;
        RenderPipeline& operator=(RenderPipeline&&) = delete;

    private:
        inline bool Initialize()
        {
            // reserve render graph
			graph.Reserve();
            return true;
        }
        inline void Release()
        {
            // clear render graph
            graph.Clear();
        }

    public:
        inline void NewPipeline(Pitaya::Core::PassKey<Pitaya::Engine::Engine>) noexcept
        {
            // Clear data left over from the previous frame.
            graph.Clear();
        }
        inline void AddRenderPass(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, const Pitaya::Core::CameraSnapshot& cameraSnapshot,  const Pitaya::Render::PostProcessSetting& setting, Pitaya::Render::RenderLayer cullingMask, Pitaya::Asset::RenderTarget* rt, float nearClip, float farClip)
        {
            // Snapshot the steps before the editor hook can change or remove the camera.
            auto& steps = graph.PostProcessSteps;
            if (setting.Steps.size() > UINT32_MAX - steps.size())
                throw std::length_error("Post-process step offset overflow.");

            const auto offset = static_cast<uint32_t>(steps.size());
            for (const auto& step : setting.Steps)
            {
                if (step.Type < PostProcessType::Invalid)
                    steps.push_back(step);
            }

            graph.Passes.emplace_back(cameraSnapshot, cullingMask, rt, nearClip, farClip, offset, static_cast<uint32_t>(steps.size()) - offset, 0);
        }
        inline void AddRenderItem(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, Pitaya::Asset::Mesh* mesh, Pitaya::Asset::Material* material, Pitaya::Render::RenderLayer layerMask, glm::mat4 model, uint32_t subMeshIndex, bool enableShadowCast, bool receiveShadow)
        {
            graph.Items.emplace_back(mesh, material, layerMask, model, subMeshIndex, enableShadowCast, receiveShadow);
        }
        inline void AddSceneLight(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, const Pitaya::Render::LightInfo& light)
        {
            graph.Lights.emplace_back(light);
        }
        inline void OverrideSceneEnv(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, const Pitaya::Asset::SkyBox* skyBox, glm::vec3 ambientColor)
        {
            graph.SceneEnv = { skyBox, ambientColor };
        }

    public:
        void Execute(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, Pitaya::Render::Renderer*);

    private:
        void SubmitRenderGraph(Pitaya::Render::Renderer*);
        void BuildShadowData(Pitaya::Render::Renderer*);

    private:
        void ComputeCSMCascades(const Pitaya::Core::CameraSnapshot& cameraSnap, float nearClip, float farClip, glm::vec3 lightDir, uint32_t matrixOffset);
        void ComputeSpotShadowMatrix(glm::vec3 lightPos, glm::vec3 lightDir, float outerAngleCos, float radius, uint32_t matrixOffset);
        void ComputePointShadowMatrices(glm::vec3 lightPos, float radius, uint32_t matrixOffset);
        void ExtractFrustumCorners(glm::mat4 invViewProj);

    private:
        RenderGraph graph;
    };
}
