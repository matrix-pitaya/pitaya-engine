#pragma once

/**
 * Defining a Pitaya engine module
 *
 * T is the kernel class managed by Module<T>.
 * Register the kernel in ModuleList.inc and declare both nested structs in
 * its public section. Give Module<T> access to their private static functions.
 * Each kernel declares all eight callbacks, even when their bodies are empty.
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
 *         };
 *         struct Callback
 *         {
 *             friend class Pitaya::Engine::Module<Example>;
 *         private:
 *             static void OnCreateCompleted(Example* kernel);
 *             static void OnInitializeCompleted(Example* kernel);
 *             static void OnReleaseCompleted(Example* kernel);
 *             static void OnDestroyCompleted();
 *             static void OnCreateFailed(Example* kernel) noexcept;
 *             static void OnInitializeFailed(Example* kernel) noexcept;
 *             static void OnReleaseFailed(Example* kernel) noexcept;
 *             static void OnDestroyFailed() noexcept;
 *         };
 *     };
 *
 * Ownership and dispatch
 *
 * Engine drives Create -> Initialize -> Release -> Destroy. Factory::Create
 * allocates the kernel with PITAYA_NEW. Factory::Destroy frees it with
 * PITAYA_DELETE. Initialize and Release manage resources owned by the kernel.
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
 * Module calls On<Operation>Failed once if Create returns nullptr, Initialize
 * returns false, or the factory or its Completed callback throws. Failed
 * callbacks must not throw. The original exception continues to the caller.
 *
 * OnCreateFailed receives nullptr if the factory did not return a kernel.
 * If OnCreateCompleted throws, Module keeps the kernel in Created for Destroy.
 * Use OnInitializeFailed to release partially acquired resources. Module
 * returns to Created, so Release skips this kernel. For example, TaskScheduler
 * stops workers that started before a later registration failed.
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
				return state == State::Initialized;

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
			if (state != State::Initialized)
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

	private:
		T* kernel = nullptr;
		State state = State::Empty;
	};
}
