#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/Thread/Thread.h>
#include<Context/Common/Module.h>
#include<Log/Common/FuncTable.h>
#include<Thread/Common/ThreadType.h>

#include<eastl/string.h>
#include<eastl/string_view.h>
#include<eastl/unordered_map.h>

#include<chrono>
#include<functional>
#include<utility>

namespace Pitaya::Thread
{
	class ThreadTracker
	{
	public:
		struct Factory
		{
			friend class Pitaya::Engine::Module<ThreadTracker>;
		private:
			static ThreadTracker* Create()
			{
				return PITAYA_NEW(ThreadTracker);
			}
			static void Destroy(ThreadTracker* threadTracker)
			{
				PITAYA_DELETE(threadTracker);
			}
			static bool Initialize(ThreadTracker* threadTracker)
			{
				return threadTracker->Initialize();
			}
			static void Release(ThreadTracker*)
			{

			}
			static bool Startup(ThreadTracker*)
			{
				return true;
			}
			static void Shutdown(ThreadTracker* threadTracker)
			{
				threadTracker->Shutdown();
			}
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<ThreadTracker>;
		private:
			static void OnCreateCompleted(ThreadTracker*) noexcept
			{

			}
			static void OnCreateFailed(ThreadTracker*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnDestroyFailed() noexcept
			{

			}
			static void OnInitializeCompleted(ThreadTracker*) noexcept
			{

			}
			static void OnInitializeFailed(ThreadTracker*) noexcept
			{

			}
			static void OnReleaseCompleted(ThreadTracker*) noexcept
			{

			}
			static void OnReleaseFailed(ThreadTracker*) noexcept
			{

			}
			static void OnStartupCompleted(ThreadTracker*) noexcept
			{

			}
			static void OnStartupFailed(ThreadTracker*) noexcept
			{

			}
			static void OnShutdownCompleted(ThreadTracker*) noexcept
			{

			}
			static void OnShutdownFailed(ThreadTracker*) noexcept
			{

			}
		};

	private:
		struct ThreadInfo
		{
			ThreadInfo(ThreadType type = ThreadType::Invalid, eastl::string_view name = "Unknown")
				: Type(type), Name(name.empty() ? "" : name.data(), name.size()) {}

			ThreadType Type;
			eastl::string Name;
		};
		struct ThreadContext
		{
			Pitaya::Core::Thread thread;
			Pitaya::Thread::ThreadTracker::ThreadInfo info;
		};
		struct ThreadRegistry
		{
		public:
			inline ThreadContext* Emplace(Pitaya::Core::Thread::Identifier id, ThreadContext&& context)
			{
				auto [it, inserted] = map.try_emplace(id, std::move(context));
				if (!inserted)
				{
					// The OS can reuse the ID of an exited thread before its record is erased.
					it->second.thread.Join();
					it->second = std::move(context);
				}
				return &it->second;
			}
			inline bool Erase(Pitaya::Core::Thread::Identifier id)
			{
				return map.erase(id) > 0;
			}
			inline ThreadContext* Find(Pitaya::Core::Thread::Identifier id)
			{
				// The main thread owns the registry. Workers use their own TLS.
				if (Current.Type != ThreadType::Main)
					return nullptr;

				const auto it = map.find(id);
				return it != map.end() ? &it->second : nullptr;
			}
			inline auto& Each() noexcept
			{
				return map;
			}

		private:
			eastl::unordered_map<Pitaya::Core::Thread::Identifier, ThreadContext, std::hash<Pitaya::Core::Thread::Identifier>> map;
		};

	private:
		ThreadTracker() = default;
		~ThreadTracker() = default;

	public:
		ThreadTracker(const ThreadTracker&) = delete;
		ThreadTracker& operator=(const ThreadTracker&) = delete;
		ThreadTracker(ThreadTracker&&) = delete;
		ThreadTracker& operator=(ThreadTracker&&) = delete;

	private:
		bool Initialize();
		void Shutdown();

	public:
		template<class Func, class... Args>
		inline Pitaya::Core::Thread::Identifier RegisterThread(ThreadType type, eastl::string_view name, Func&& func, Args&&... args)
		{
			if (Current.Type != ThreadType::Main || type == ThreadType::Main || type == ThreadType::Invalid)
				return Pitaya::Core::Thread::Identifier::Invalid;

			ThreadContext threadContext{ .info = { type, name } };
			// Own the name before starting the thread, even when the caller uses a stack buffer.
			threadContext.thread = Pitaya::Core::Thread(
				[info = threadContext.info, entry = std::forward<Func>(func)](auto&&... parameters) mutable
				{
					Current = std::move(info);
					std::invoke(std::move(entry), std::forward<decltype(parameters)>(parameters)...);
				}, std::forward<Args>(args)...);

			Pitaya::Core::Thread::Identifier id = threadContext.thread.GetThreadId();
			auto* registered = registry.Emplace(id, std::move(threadContext));
			Pitaya::Log::Info("{} thread created and registered", registered->info.Name);
			return id;
		}
		inline bool JoinThread(Pitaya::Core::Thread::Identifier id)
		{
			auto* context = registry.Find(id);
			if (!context || context->info.Type == ThreadType::Main)
			{
				Pitaya::Log::Error("Cannot join thread {}", static_cast<uint64_t>(id));
				return false;
			}

			if (!context->thread.Joinable())
				return true;

			if (!context->thread.Join())
			{
				Pitaya::Log::Error("{} thread join fail", context->info.Name);
				return false;
			}

			Pitaya::Log::Info("{} thread join success", context->info.Name);
			return true;
		}
		inline bool UnregisterThread(Pitaya::Core::Thread::Identifier id)
		{
			return JoinThread(id) && registry.Erase(id);
		}
		inline bool UnregisterThread(Pitaya::Core::Thread::Identifier id, std::chrono::milliseconds timeout)
		{
			auto* context = registry.Find(id);
			if (!context || context->info.Type == ThreadType::Main)
			{
				Pitaya::Log::Error("Cannot unregister thread {}", static_cast<uint64_t>(id));
				return false;
			}

			if (context->thread.Joinable())
			{
				if (context->thread.JoinWaitForMilliseconds(timeout))
				{
					Pitaya::Log::Info("{} thread join success", context->info.Name);
				}
				else
				{
					Pitaya::Log::Error("{} thread join timeout and terminated", context->info.Name);
				}
			}

			return registry.Erase(id);
		}
		inline bool GetIsInThread(ThreadType type) const noexcept
		{
			return type != ThreadType::Invalid && Current.Type == type;
		}
		inline bool GetThreadIsRunning(Pitaya::Core::Thread::Identifier id)
		{
			if (auto* context = registry.Find(id))
				return context->thread.IsRunning();

			return Current.Type != ThreadType::Invalid && id == Pitaya::Core::Thread::GetCurrentThreadId();
		}
		inline eastl::string_view GetThreadName(Pitaya::Core::Thread::Identifier id)
		{
			if (auto* context = registry.Find(id))
				return context->info.Name;

			if (id == Pitaya::Core::Thread::GetCurrentThreadId())
				return Current.Name;

			return "try find unregistered thread";
		}
		inline eastl::string_view GetCurrentThreadName() const noexcept
		{
			return Current.Name;
		}

	private:
		static thread_local ThreadInfo Current;

	private:
		ThreadRegistry registry;
	};
}
