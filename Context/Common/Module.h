#pragma once

/**
 * Defining a Pitaya engine module
 *
 * T is the kernel class managed by Module<T>.
 * Register the kernel in ModuleList.inc and declare both nested structs in
 * its public section. Give Module<T> access to their private static functions.
 * Each kernel declares all twelve callbacks, even when their bodies are empty.
 *
 * Example kernel declaration
 *
 *     class Example
 *     {
 *     public:
 *         struct Factory
 *         {
 *             friend class Pitaya::Engine::Module<Example>;
 *         private:
 *             static Example* Create();
 *             static void Destroy(Example* kernel);
 *             static bool Initialize(Example* kernel);
 *             static void Release(Example* kernel);
 *             static bool Startup(Example* kernel);
 *             static void Shutdown(Example* kernel);
 *         };
 *         struct Callback
 *         {
 *             friend class Pitaya::Engine::Module<Example>;
 *         private:
 *             static void OnCreateCompleted(Example* kernel);
 *             static void OnCreateFailed(Example* kernel) noexcept;
 *             static void OnDestroyCompleted();
 *             static void OnDestroyFailed() noexcept;
 *             static void OnInitializeCompleted(Example* kernel);
 *             static void OnInitializeFailed(Example* kernel) noexcept;
 *             static void OnReleaseCompleted(Example* kernel);
 *             static void OnReleaseFailed(Example* kernel) noexcept;
 *             static void OnStartupCompleted(Example* kernel);
 *             static void OnStartupFailed(Example* kernel) noexcept;
 *             static void OnShutdownCompleted(Example* kernel);
 *             static void OnShutdownFailed(Example* kernel) noexcept;
 *         };
 *     };
 *
 * Ownership and dispatch
 *
 * Engine drives Create -> Initialize -> Startup -> Shutdown -> Release -> Destroy.
 * Factory::Create allocates the kernel with PITAYA_NEW. Factory::Destroy
 * frees it with PITAYA_DELETE. Initialize prepares resources for each module
 * before Startup launches workers and connects services. Shutdown stops work
 * while dependencies are still alive. Release frees the prepared resources
 * after every started module has shut down.
 * Extra arguments from Engine go to the matching Factory function after the
 * kernel pointer, or directly to Create. Callbacks receive no extra arguments.
 *
 * Module calls On<Operation>Completed after the factory succeeds and before
 * it commits the new state. For example, Configurator imports its settings
 * in OnCreateCompleted. A state check that skips the operation also skips
 * both callbacks.
 *
 * Failure handling
 *
 * Module calls On<Operation>Failed once if Create returns nullptr, Initialize or
 * Startup returns false, or the factory or its Completed callback throws. Failed
 * callbacks must not throw. The original exception continues to the caller.
 *
 * OnCreateFailed receives nullptr if the factory did not return a kernel.
 * If OnCreateCompleted throws, Module keeps the kernel in Created for Destroy.
 * Use OnInitializeFailed to release partially acquired resources. Module
 * returns to Created, so Release skips this kernel.
 * OnStartupFailed stops partially started work, such as registered workers.
 * Module returns to Initialized. Shutdown skips modules that never started,
 * but Release still runs for them. OnShutdownFailed leaves the module Stopped
 * so Release can run without repeating Shutdown.
 * After OnReleaseFailed, Module enters Released so Destroy can still run.
 * Module clears its pointer before Factory::Destroy. OnDestroyCompleted and
 * OnDestroyFailed take no arguments because the kernel may already be gone.
 * The final state is Empty even if destruction fails.
 */

#include<eastl/finally.h>
#include<cstdint>
#include<utility>

namespace Pitaya::Engine
{
	class Engine;

	template<typename T>
	class Module
	{
		friend class Pitaya::Engine::Engine;
	private:
		enum class State : uint32_t
		{
			Empty,
			Creating,
			Created,
			Initializing,
			Initialized,
			Starting,
			Started,
			ShuttingDown,
			Stopped,
			Releasing,
			Released,
			Destroying,
		};

	private:
		Module() = default;
		~Module() = default;

	public:
		Module(const Module&) = delete;
		Module& operator=(const Module&) = delete;
		Module(Module&&) = delete;
		Module& operator=(Module&&) = delete;

	public:
		T* operator->() 
		{ 
			return kernel;
		}
		const T* operator->() const 
		{ 
			return kernel;
		}

	public:
		inline explicit constexpr operator bool() const noexcept
		{
			return kernel != nullptr;
		}

	public:
		inline T* GetKernel() const noexcept
		{
			return kernel;
		}

	private:
		template<typename... Args>
		inline bool Create(Args&&... args)
		{
			if (state != State::Empty)
				return false;

			state = State::Creating;
			auto OnError = eastl::make_finally([this]() noexcept
			{
				T::Callback::OnCreateFailed(kernel);
				// Keep the kernel for Destroy if OnCreateCompleted throws.
				state = kernel ? State::Created : State::Empty;
			});

			kernel = T::Factory::Create(std::forward<Args>(args)...);
			if (!kernel)
				return false;

			T::Callback::OnCreateCompleted(kernel);
			OnError.dismiss();
			state = State::Created;
			return true;
		}
		template<typename... Args>
		inline void Destroy(Args&&... args)
		{
			if (state != State::Created && state != State::Released)
				return;

			state = State::Destroying;
			auto OnError = eastl::make_finally([this]() noexcept
			{
				T::Callback::OnDestroyFailed();
				state = State::Empty;
			});

			T::Factory::Destroy(std::exchange(kernel, nullptr), std::forward<Args>(args)...);
			T::Callback::OnDestroyCompleted();
			OnError.dismiss();
			state = State::Empty;
		}
		template<typename... Args>
		inline bool Initialize(Args&&... args)
		{
			if (state != State::Created)
				return state == State::Initialized || state == State::Started;

			state = State::Initializing;
			auto OnError = eastl::make_finally([this]() noexcept
			{
				T::Callback::OnInitializeFailed(kernel);
				state = State::Created;
			});

			if (!T::Factory::Initialize(kernel, std::forward<Args>(args)...))
				return false;

			T::Callback::OnInitializeCompleted(kernel);
			OnError.dismiss();
			state = State::Initialized;
			return true;
		}
		template<typename... Args>
		inline void Release(Args&&... args)
		{
			if (state != State::Initialized && state != State::Stopped)
				return;

			state = State::Releasing;
			auto OnError = eastl::make_finally([this]() noexcept
			{
				T::Callback::OnReleaseFailed(kernel);
				state = State::Released;
			});

			T::Factory::Release(kernel, std::forward<Args>(args)...);
			T::Callback::OnReleaseCompleted(kernel);
			OnError.dismiss();
			state = State::Released;
		}
		template<typename... Args>
		inline bool Startup(Args&&... args)
		{
			if (state != State::Initialized)
				return state == State::Started;

			state = State::Starting;
			auto OnError = eastl::make_finally([this]() noexcept
			{
				T::Callback::OnStartupFailed(kernel);
				state = State::Initialized;
			});

			if (!T::Factory::Startup(kernel, std::forward<Args>(args)...))
				return false;

			T::Callback::OnStartupCompleted(kernel);
			OnError.dismiss();
			state = State::Started;
			return true;
		}
		template<typename... Args>
		inline void Shutdown(Args&&... args)
		{
			if (state != State::Started)
				return;

			state = State::ShuttingDown;
			auto OnError = eastl::make_finally([this]() noexcept
			{
				T::Callback::OnShutdownFailed(kernel);
				state = State::Stopped;
			});

			T::Factory::Shutdown(kernel, std::forward<Args>(args)...);
			T::Callback::OnShutdownCompleted(kernel);
			OnError.dismiss();
			state = State::Stopped;
		}

	private:
		T* kernel = nullptr;
		State state = State::Empty;
	};
}
