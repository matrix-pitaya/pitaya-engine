#pragma once

#include<Context/Context.h>
#include<Core/Thread/Thread.h>
#include<Thread/Common/ThreadType.h>
#include<eastl/string_view.h>
#include<stdexcept>

namespace Pitaya::Engine
{
	template<>
	struct FuncTable<Pitaya::Thread::ThreadTracker>
	{
		friend class Pitaya::Engine::Engine;
	private:
		FuncTable() = default;
		~FuncTable() = default;

	public:
		FuncTable(const FuncTable&) = delete;
		FuncTable& operator=(const FuncTable&) = delete;
		FuncTable(FuncTable&&) = delete;
		FuncTable& operator=(FuncTable&&) = delete;
			
		inline bool Verify() const
		{
			if (!OnRegisterThread) { throw std::runtime_error("FuncTable miss [Thread::RegisterThread] Function!"); }
			if (!OnJoinThread) { throw std::runtime_error("FuncTable miss [Thread::JoinThread] Function!"); }
			if (!OnUnregisterThread) { throw std::runtime_error("FuncTable miss [Thread::UnregisterThread] Function!"); }
			if (!OnGetThreadName) { throw std::runtime_error("FuncTable miss [Thread::GetThreadName] Function!"); }
			if (!OnGetCurrentThreadName) { throw std::runtime_error("FuncTable miss [Thread::GetCurrentThreadName] Function!"); }
			if (!OnGetThreadIsRunning) { throw std::runtime_error("FuncTable miss [Thread::GetThreadIsRunning] Function!"); }
			if (!OnGetIsInThread) { throw std::runtime_error("FuncTable miss [Thread::GetIsInThread] Function!"); }
			return true;
		}
		inline void Nullify() noexcept
		{
			OnRegisterThread = nullptr;
			OnJoinThread = nullptr;
			OnUnregisterThread = nullptr;
			OnGetThreadName = nullptr;
			OnGetCurrentThreadName = nullptr;
			OnGetThreadIsRunning = nullptr;
			OnGetIsInThread = nullptr;
		}

	public:
		inline Pitaya::Core::Thread::Identifier InvokeOnRegisterThread(Pitaya::Thread::ThreadType type, eastl::string_view name, void(*Thread)(void*, void*), void* bootstraper, void* args)
		{
			return OnRegisterThread(type, name, Thread, bootstraper, args);
		}
		inline bool InvokeOnJoinThread(Pitaya::Core::Thread::Identifier id) noexcept
		{
			return OnJoinThread(id);
		}
		inline bool InvokeOnUnregisterThread(Pitaya::Core::Thread::Identifier id) noexcept
		{
			return OnUnregisterThread(id);
		}
		inline eastl::string_view InvokeOnGetThreadName(Pitaya::Core::Thread::Identifier id) noexcept
		{
			return OnGetThreadName(id);
		}
		inline eastl::string_view InvokeOnGetCurrentThreadName() noexcept
		{
			return OnGetCurrentThreadName();
		}
		inline bool InvokeOnGetThreadIsRunning(Pitaya::Core::Thread::Identifier id) noexcept
		{
			return OnGetThreadIsRunning(id);
		}
		inline bool InvokeOnGetIsInThread(Pitaya::Thread::ThreadType type) noexcept
		{
			return OnGetIsInThread(type);
		}

	private:
		Pitaya::Core::Thread::Identifier (ENGINE_CALL *OnRegisterThread)(Pitaya::Thread::ThreadType, eastl::string_view, void(*)(void*, void*), void*, void*) = nullptr;
		bool (ENGINE_CALL *OnUnregisterThread)(Pitaya::Core::Thread::Identifier) noexcept = nullptr;
		eastl::string_view(ENGINE_CALL *OnGetThreadName)(Pitaya::Core::Thread::Identifier) noexcept = nullptr;
		bool (ENGINE_CALL *OnGetThreadIsRunning)(Pitaya::Core::Thread::Identifier) noexcept = nullptr;
		bool (ENGINE_CALL *OnGetIsInThread)(Pitaya::Thread::ThreadType) noexcept = nullptr;
		eastl::string_view (ENGINE_CALL *OnGetCurrentThreadName)() noexcept = nullptr;
		bool (ENGINE_CALL *OnJoinThread)(Pitaya::Core::Thread::Identifier) noexcept = nullptr;
	};
}

namespace Pitaya::Thread
{
	// The main thread manages the registry. Other threads can query only themselves.
	inline Pitaya::Core::Thread::Identifier RegisterThread(Pitaya::Thread::ThreadType type, eastl::string_view name, void(*Thread)(void*, void*), void* bootstraper, void* args)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Thread::ThreadTracker>().InvokeOnRegisterThread(type, name, Thread, bootstraper, args);
	}
	// Join during shutdown and retain the thread information until the tracker is destroyed.
	inline bool JoinThread(Pitaya::Core::Thread::Identifier id) noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Thread::ThreadTracker>().InvokeOnJoinThread(id);
	}
	// Join and erase a thread that is leaving the pool at runtime.
	inline bool UnregisterThread(Pitaya::Core::Thread::Identifier id) noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Thread::ThreadTracker>().InvokeOnUnregisterThread(id);
	}
	inline eastl::string_view GetThreadName(Pitaya::Core::Thread::Identifier id) noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Thread::ThreadTracker>().InvokeOnGetThreadName(id);
	}
	inline eastl::string_view GetCurrentThreadName() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Thread::ThreadTracker>().InvokeOnGetCurrentThreadName();
	}
	inline bool GetThreadIsRunning(Pitaya::Core::Thread::Identifier id) noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Thread::ThreadTracker>().InvokeOnGetThreadIsRunning(id);
	}
	inline bool GetIsInThread(Pitaya::Thread::ThreadType type) noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Thread::ThreadTracker>().InvokeOnGetIsInThread(type);
	}
	inline bool IsMainThread() noexcept
	{
		return GetIsInThread(ThreadType::Main);
	}
	inline bool IsRenderThread() noexcept
	{
		return GetIsInThread(ThreadType::Render);
	}
	inline bool IsPhysicsThread() noexcept
	{
		return GetIsInThread(ThreadType::Physics);
	}
	inline bool IsLogThread() noexcept
	{
		return GetIsInThread(ThreadType::Log);
	}
}
