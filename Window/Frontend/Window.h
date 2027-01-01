#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/Storage/Storage.h>
#include<Core/PassKey/PassKey.h>
#include<Context/Common/Module.h>
#include<Input/Common/KeyCode.h>
#include<Window/Common/Platform.h>
#include<Window/Frontend/Window.h>

#include<array>
#include<glm.hpp>

namespace Pitaya::Window
{
	class Window
	{
	public:
		struct Factory
		{
			friend class Pitaya::Engine::Module<Window>;
		private:
			static Window* Create()
			{
				return PITAYA_NEW(Window);
			}
			static void Destroy(Window* renderer)
			{
				PITAYA_DELETE(renderer);
			}
			static bool Initialize(Window* window, int width, int height, const char* title)
			{
				return window->Initialize(width, height, title);
			}
			static void Release(Window* window)
			{
				window->Release();
			}
			static bool Startup(Window* window)
			{
				return window->Startup();
			}
			static void Shutdown(Window*)
			{

			}
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<Window>;
		private:
			static void OnCreateCompleted(Window*) noexcept
			{

			}
			static void OnCreateFailed(Window*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnDestroyFailed() noexcept
			{

			}
			static void OnInitializeCompleted(Window*) noexcept
			{

			}
			static void OnInitializeFailed(Window*) noexcept
			{

			}
			static void OnReleaseCompleted(Window*) noexcept
			{

			}
			static void OnReleaseFailed(Window*) noexcept
			{

			}
			static void OnStartupCompleted(Window*) noexcept
			{

			}
			static void OnStartupFailed(Window*) noexcept
			{

			}
			static void OnShutdownCompleted(Window*) noexcept
			{

			}
			static void OnShutdownFailed(Window*) noexcept
			{

			}
		};

	private:
		Window() = default;
		~Window() = default;

	public:
		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;
		Window(Window&&) = delete;
		Window& operator=(Window&&) = delete;

	private:
		bool Initialize(int width, int height, const char* title);
		void Release();
		bool Startup();

	public:
		void PollEvents(Pitaya::Core::PassKey<Pitaya::Engine::Engine>) const;
		void CloseWindow(Pitaya::Core::PassKey<Pitaya::Engine::Engine>) const;

	public:
		bool IsClose() const;
		void* GetNativeWindow() const;
		glm::uvec2 GetWindowSize() const;
		
	public:
		inline Pitaya::Input::KeyCode ToKeyCode(int key) const noexcept
		{
			return (key < 0 || static_cast<size_t>(key) >= map.size()) ? Pitaya::Input::KeyCode::Invalid : map[key];
		}

	private:
		std::array<Pitaya::Input::KeyCode, 512> map = {};
		Pitaya::Core::Storage<sizeof(void*)> backendStorage;
		bool isInitialized = false;
	};
}
