#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>
#include<Core/Color/Color.h>
#include<Context/Common/Module.h>
#include<Serialize/Serializable.h>
#include<Render/Common/API.h>
#include<Physics/Common/API.h>
#include<Window/Common/Platform.h>
#include<Graphic/Common/FrameBufferSpecification.h>
#include<Event/Common/Event.h>
#include<Config/Common/FunctionTable.h>

#include<eastl/string.h>
#include<eastl/string_view.h>

namespace Pitaya::Config
{
	class Configurator
	{
	public:
		struct Factory
		{
			friend class Pitaya::Engine::Module<Configurator>;
		private:
			static Configurator* Create()
			{
				return PITAYA_NEW(Configurator);
			}
			static void Destroy(Configurator* configurator)
			{
				PITAYA_DELETE(configurator);
			}
			static bool Initialize(Configurator*)
			{
				return true;
			}
			static void Release(Configurator*)
			{

			}
			static bool Startup(Configurator* configurator)
			{
				return configurator->Startup();
			}
			static void Shutdown(Configurator* configurator)
			{
				configurator->Shutdown();
			}
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<Configurator>;
		private:
			static void OnCreateCompleted(Configurator* configurator)
			{
				configurator->Import();
			}
			static void OnCreateFailed(Configurator*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnDestroyFailed() noexcept
			{

			}
			static void OnInitializeCompleted(Configurator*) noexcept
			{

			}
			static void OnInitializeFailed(Configurator*) noexcept
			{

			}
			static void OnReleaseCompleted(Configurator*) noexcept
			{

			}
			static void OnReleaseFailed(Configurator*) noexcept
			{

			}
			static void OnStartupCompleted(Configurator*) noexcept
			{

			}
			static void OnStartupFailed(Configurator*) noexcept
			{

			}
			static void OnShutdownCompleted(Configurator*) noexcept
			{

			}
			static void OnShutdownFailed(Configurator*) noexcept
			{

			}
		};

	private:
		struct ConfigInfo final : public Pitaya::Serialize::Serializable
		{
			//Engine
			eastl::string Name = "Pitaya";
			eastl::string Version = PITAYA_VERSION;

			//Physics
			Pitaya::Physics::API PhysicsAPI = Pitaya::Physics::API::Bullet;

			//Render
			Pitaya::Render::API RenderAPI = Pitaya::Render::API::OpenGL;
			Pitaya::Graphic::FrameBufferSpecification MainSceneSpec = { 1600, 900, 4, Pitaya::Graphic::PixelFormat::RGBA16F, Pitaya::Graphic::PixelFormat::Depth24_Stencil8 };
			Pitaya::Graphic::FrameBufferSpecification MainPingPongSpec = { 1600, 900, 1, Pitaya::Graphic::PixelFormat::RGBA16F, Pitaya::Graphic::PixelFormat::Invalid };
			Pitaya::Graphic::FrameBufferSpecification MainFinalSpec = { 1600, 900, 1, Pitaya::Graphic::PixelFormat::RGBA8,    Pitaya::Graphic::PixelFormat::Invalid };
			bool EnableVSync = true;

			//Window
			Pitaya::Window::Platform WindowPlatform = Pitaya::Window::Platform::GLFW;
			int32_t WindowWidth = 1600;
			int32_t WindowHeight = 900;

		public:
			void Serialize(Pitaya::Serialize::SerializeContext& context) const override;
			void Deserialize(const Pitaya::Serialize::DeserializeContext& context) override;
		};

	private:
		Configurator() = default;
		~Configurator() = default;

	public:
		Configurator(const Configurator&) = delete;
		Configurator& operator=(const Configurator&) = delete;
		Configurator(Configurator&&) = delete;
		Configurator& operator=(Configurator&&) = delete;

	private:
		bool Startup();
		void Shutdown();

	private:
		bool Import();
		bool Export();

	public:
		inline Pitaya::Render::API GetRenderAPI() const noexcept
		{
			return info.RenderAPI;
		}
		inline Pitaya::Physics::API GetPhysicsAPI() const noexcept
		{
			return info.PhysicsAPI;
		}
		inline Pitaya::Window::Platform GetWindowPlatform() const noexcept
		{
			return info.WindowPlatform;
		}
		inline Pitaya::Graphic::FrameBufferSpecification GetMainSceneSpec() const noexcept
		{
			return info.MainSceneSpec;
		}
		inline Pitaya::Graphic::FrameBufferSpecification GetMainPingPongSpec() const noexcept
		{
			return info.MainPingPongSpec;
		}
		inline Pitaya::Graphic::FrameBufferSpecification GetMainFinalSpec() const noexcept
		{
			return info.MainFinalSpec;
		}
		inline eastl::string_view GetWindowName()  const noexcept
		{
			return info.Name;
		}
		inline int32_t GetWindowWidth() const noexcept
		{
			return info.WindowWidth;
		}
		inline int32_t GetWindowHeight() const noexcept
		{
			return info.WindowHeight;
		}
		inline bool GetEnableVSync() const noexcept
		{
			return info.EnableVSync;
		}

	private:
		void OnWindowFramebufferResetSize(Pitaya::Event::Event event);

	private:
		inline static void OnWindowFramebufferResetSize(void* listener, Pitaya::Event::Event event)
		{
			static_cast<Configurator*>(listener)->OnWindowFramebufferResetSize(event);
		}

	private:
		inline static constexpr const char* fileName = "engine.cfg";

	private:
		Pitaya::Config::Configurator::ConfigInfo info;
		Pitaya::Event::EventToken windowFramebufferResetSizeToken;
	};
}
