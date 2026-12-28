#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/Container/SlotMap.h>
#include<Core/Utils/Check.h>
#include<Context/Common/Module.h>
#include<Graphic/Common/GraphicResource.h>
#include<Thread/Common/FuncTable.h>
#include<Graphic/Frontend/Texture/Texture2D.h>
#include<Graphic/Frontend/Texture/TextureCubemap.h>
#include<Graphic/Frontend/Texture/Texture2DArray.h>
#include<Graphic/Frontend/Shader/Shader.h>
#include<Graphic/Frontend/Buffer/FrameBuffer.h>
#include<Graphic/Frontend/Buffer/ShaderStorageBuffer.h>
#include<Graphic/Frontend/Buffer/UniformBuffer.h>
#include<Graphic/Frontend/Buffer/VertexBuffer.h>
#include<Graphic/Frontend/Buffer/IndexBuffer.h>
#include<Graphic/Frontend/Buffer/VertexArray.h>
#include<Log/Common/FuncTable.h>

#include<eastl/string.h>
#include<tuple>
#include<type_traits>
#include<utility>

namespace Pitaya::Graphic
{
    class RHIDevice
    {
    public:
        struct Factory
        {
            friend class Pitaya::Engine::Module<RHIDevice>;
        private:
            static RHIDevice* Create()
            {
                return PITAYA_NEW(RHIDevice);
            }
            static void Destroy(RHIDevice* rhiDevice)
            {
                PITAYA_DELETE(rhiDevice);
            }
            static bool Initialize(RHIDevice* rhiDevice)
            {
                return rhiDevice->Initialize();
            }
            static void Release(RHIDevice* rhiDevice)
            {
                rhiDevice->Release();
            }
        };
        struct Callback
        {
            friend class Pitaya::Engine::Module<RHIDevice>;
        private:
            static void OnCreateCompleted(RHIDevice*) noexcept
            {

            }
            static void OnInitializeCompleted(RHIDevice*) noexcept
            {

            }
            static void OnReleaseCompleted(RHIDevice*) noexcept
            {

            }
            static void OnDestroyCompleted() noexcept
            {

            }
            static void OnCreateFailed(RHIDevice*) noexcept
            {

            }
            static void OnInitializeFailed(RHIDevice*) noexcept
            {

            }
            static void OnReleaseFailed(RHIDevice*) noexcept
            {

            }
            static void OnDestroyFailed() noexcept
            {

            }
        };

    private:
        struct RHIRegistry
        {
        public:
            template<GraphicResource T, typename... Args>
            inline auto Create(Args&&... args) 
            {
                try 
                {
                    auto& map = std::get<Pitaya::Core::SlotMap<T>>(maps);
                    return map.Emplace(T::Factory::Create(std::forward<Args>(args)...));
                }
                catch (const std::exception& e) 
                {
                    Pitaya::Log::Error(eastl::string("RHI: Create [") + typeid(T).name() + "] failed! " + e.what());
                    return Pitaya::Core::SlotMap<T>::Handle::Invalid;
                }
                catch (...)
                {
                    Pitaya::Log::Error(eastl::string("RHI: Create [") + typeid(T).name() + "] failed! unknown error!");
                    return Pitaya::Core::SlotMap<T>::Handle::Invalid;
                }
            }
            template<GraphicResource T>
            inline bool Destroy(auto handle)
            {
                auto& map = std::get<Pitaya::Core::SlotMap<T>>(maps);
                if (auto* item = map.Get(handle))
                {
                    T::Factory::Destroy(*item);
                    return map.Remove(handle);
                }
                return false;
            }
            template<GraphicResource T>
            inline bool Get(auto handle, T& outItem) const
            {
                return std::get<Pitaya::Core::SlotMap<T>>(maps).Get(handle, outItem);
            }
            inline void DestroyAll() 
            {
                std::apply([](auto&... map)
                    {
                        ([&](auto& m) 
                        {
                            for (auto [handle, item] : m.Each()) 
                            {
                                using T = std::remove_const_t<std::remove_reference_t<decltype(item)>>;
                                T::Factory::Destroy(item);
                            }
                            m.Clear();
                        }(map), ...);
                    }, maps);
            }

        private:
			std::tuple< //主线程只允许拷贝传递Handle 渲染线程通过Handle访问GPU资源 因此不需要加锁 SlotMap仅允许通过渲染线程访问
                Pitaya::Core::SlotMap<VertexArray>,
                Pitaya::Core::SlotMap<VertexBuffer>,
                Pitaya::Core::SlotMap<IndexBuffer>,
                Pitaya::Core::SlotMap<Shader>,
                Pitaya::Core::SlotMap<Texture2D>,
                Pitaya::Core::SlotMap<TextureCubemap>,
                Pitaya::Core::SlotMap<Texture2DArray>,
                Pitaya::Core::SlotMap<UniformBuffer>,
                Pitaya::Core::SlotMap<FrameBuffer>,
                Pitaya::Core::SlotMap<ShaderStorageBuffer>> maps;
        };

    private:
        RHIDevice() = default;
        ~RHIDevice() = default;

    public:
        RHIDevice(const RHIDevice&) = delete;
        RHIDevice& operator=(const RHIDevice&) = delete;
        RHIDevice(RHIDevice&&) = delete;
        RHIDevice& operator=(RHIDevice&&) = delete;

    private:
        bool Initialize();
        void Release();
        
    public:
        template<GraphicResource T, typename... Args>
        inline auto Create(Args&&... args)
        {
            PITAYA_CHECK(Pitaya::Thread::IsRenderThread());
            return registry.Create<T>(std::forward<Args>(args)...);
        }
        template<GraphicResource T>
        inline bool Destroy(typename Pitaya::Core::SlotMap<T>::Handle handle)
        {
            PITAYA_CHECK(Pitaya::Thread::IsRenderThread());
            return registry.Destroy<T>(handle);
        }
        template<GraphicResource T>
        inline bool Get(typename Pitaya::Core::SlotMap<T>::Handle handle, T& out) const
        {
            PITAYA_CHECK(Pitaya::Thread::IsRenderThread());
            return registry.Get<T>(handle, out);
        }
        inline void DestroyAllGPUResource()
        {
            PITAYA_CHECK(Pitaya::Thread::IsRenderThread());
            registry.DestroyAll();
        }
        inline bool LinkVertexArray(Pitaya::Core::SlotMap<VertexArray>::Handle vaoHandle,
            Pitaya::Core::SlotMap<VertexBuffer>::Handle vboHandle, Pitaya::Core::SlotMap<IndexBuffer>::Handle eboHandle)
        {
            PITAYA_CHECK(Pitaya::Thread::IsRenderThread());
            Pitaya::Graphic::VertexArray vao;
            Pitaya::Graphic::VertexBuffer vbo;
            Pitaya::Graphic::IndexBuffer ebo;
            if (registry.Get<Pitaya::Graphic::VertexArray>(vaoHandle, vao) &&
                registry.Get<Pitaya::Graphic::VertexBuffer>(vboHandle, vbo) &&
                registry.Get<Pitaya::Graphic::IndexBuffer>(eboHandle, ebo))
            {
                Pitaya::Graphic::VertexArray::Operate::Link(vao, vbo, ebo);
                return true;
            }

            Pitaya::Log::Error("RHIDevice::LinkVertexArray Failed! Invalid Handle.");
            return false;
        }

    private:
        RHIRegistry registry;
    };
}
