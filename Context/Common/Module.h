#pragma once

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
			auto finish = eastl::make_finally([this]() noexcept { state = kernel ? State::Created : State::Empty; });
			kernel = T::Factory::Create(std::forward<Args>(args)...);
			return kernel != nullptr;
		}
		template<typename... Args>
		inline void Destroy(Args&&... args)
		{
			if (state != State::Created && state != State::Released)
				return;

			state = State::Destroying;
			auto finish = eastl::make_finally([this]() noexcept { state = State::Empty; });
			T::Factory::Destroy(std::exchange(kernel, nullptr), std::forward<Args>(args)...);
		}
		template<typename... Args>
		inline bool Initialize(Args&&... args)
		{
			if (state != State::Created)
				return state == State::Initialized;

			state = State::Initializing;
			auto finish = eastl::make_finally([this]() noexcept { state = State::Created; });

			if (!T::Lifecycle::Initialize(kernel, std::forward<Args>(args)...))
				return false;

			finish.dismiss();
			state = State::Initialized;
			return true;
		}
		template<typename... Args>
		inline void Release(Args&&... args)
		{
			if (state != State::Initialized)
				return;

			state = State::Releasing;
			auto finish = eastl::make_finally([this]() noexcept { state = State::Released; });
			T::Lifecycle::Release(kernel, std::forward<Args>(args)...);
		}

	private:
		T* kernel = nullptr;
		State state = State::Empty;
	};
}
