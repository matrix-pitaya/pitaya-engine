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
 *             static void OnCreate(Example* kernel);
 *             static void OnInitialize(Example* kernel);
 *             static void OnRelease(Example* kernel);
 *             static void OnDestroy();
 *             static void OnCreateError(Example* kernel) noexcept;
 *             static void OnInitializeError(Example* kernel) noexcept;
 *             static void OnReleaseError(Example* kernel) noexcept;
 *             static void OnDestroyError() noexcept;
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
 * Module calls the matching success callback after the factory operation
 * succeeds and before committing the new state. For example, Configurator
 * imports its settings in OnCreate. A call skipped by a state check invokes
 * neither the factory nor a callback.
 *
 * Failure handling
 *
 * A null Create result, a false Initialize result, or an exception from a
 * factory operation or its success callback triggers the matching error
 * callback once. Error callbacks must not throw. Exceptions propagate to
 * the caller after the error callback runs.
 *
 * OnCreateError receives nullptr if creation failed before returning a kernel.
 * If OnCreate throws, Module retains the kernel in Created for later Destroy.
 * Use OnInitializeError to release partially acquired resources. Module returns
 * to Created, so normal Release will skip this kernel. See TaskScheduler for
 * how to stop workers that started before a later registration failed.
 * OnReleaseError leaves the module Released so that Destroy can still run.
 * Module clears its pointer before Factory::Destroy. Both destroy callbacks
 * take no arguments because the kernel may already be gone. The final state
 * is Empty even if destruction fails.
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
				T::Callback::OnCreateError(kernel);
				// OnCreate may throw after allocation. Keep the kernel available for Destroy.
				state = kernel ? State::Created : State::Empty;
			});

			kernel = T::Factory::Create(std::forward<Args>(args)...);
			if (!kernel)
				return false;

			T::Callback::OnCreate(kernel);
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
				T::Callback::OnDestroyError();
				state = State::Empty;
			});

			T::Factory::Destroy(std::exchange(kernel, nullptr), std::forward<Args>(args)...);
			T::Callback::OnDestroy();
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
				T::Callback::OnInitializeError(kernel);
				state = State::Created;
			});

			if (!T::Factory::Initialize(kernel, std::forward<Args>(args)...))
				return false;

			T::Callback::OnInitialize(kernel);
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
				T::Callback::OnReleaseError(kernel);
				state = State::Released;
			});

			T::Factory::Release(kernel, std::forward<Args>(args)...);
			T::Callback::OnRelease(kernel);
			OnError.dismiss();
			state = State::Released;
		}

	private:
		T* kernel = nullptr;
		State state = State::Empty;
	};
}
