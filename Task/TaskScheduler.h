#pragma once

#include<Core/Thread/Thread.h>
#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>
#include<Context/Common/Module.h>
#include<Log/Common/FuncTable.h>

#include<eastl/vector.h>
#include<eastl/string.h>
#include<eastl/string_view.h>
#include<atomic>
#include<chrono>
#include<functional>
#include<queue>
#include<utility>
#include<condition_variable>
#include<mutex>

namespace Pitaya::Task
{
	class TaskScheduler
	{
	public:
		struct Factory
		{
			friend class Pitaya::Engine::Module<TaskScheduler>;
		private:
			static TaskScheduler* Create()
			{
				return PITAYA_NEW(TaskScheduler);
			}
			static void Destroy(TaskScheduler* taskScheduler)
			{
				PITAYA_DELETE(taskScheduler);
			}
			static bool Initialize(TaskScheduler* taskScheduler)
			{
				return taskScheduler->Initialize();
			}
			static void Release(TaskScheduler* taskScheduler)
			{
				taskScheduler->Release();
			}
			static bool Startup(TaskScheduler* taskScheduler)
			{
				return taskScheduler->Startup();
			}
			static void Shutdown(TaskScheduler* taskScheduler)
			{
				taskScheduler->Shutdown();
			}
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<TaskScheduler>;
		private:
			static void OnCreateCompleted(TaskScheduler*) noexcept
			{

			}
			static void OnCreateFailed(TaskScheduler*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnDestroyFailed() noexcept
			{

			}
			static void OnInitializeCompleted(TaskScheduler*) noexcept
			{

			}
			static void OnInitializeFailed(TaskScheduler*) noexcept
			{

			}
			static void OnReleaseCompleted(TaskScheduler*) noexcept
			{

			}
			static void OnReleaseFailed(TaskScheduler*) noexcept
			{

			}
			static void OnStartupCompleted(TaskScheduler*) noexcept
			{

			}
			static void OnStartupFailed(TaskScheduler* taskScheduler) noexcept
			{
				taskScheduler->Shutdown();
			}
			static void OnShutdownCompleted(TaskScheduler*) noexcept
			{

			}
			static void OnShutdownFailed(TaskScheduler*) noexcept
			{

			}
		};

	private:
		struct Job
		{
			explicit Job(std::function<void()> func, eastl::string_view name, bool trace)
				:func(std::move(func)), name(name.empty() ? "" : name.data(), name.size()), trace(trace) {}
			Job() = default;
			Job(const Job&) = delete;
			Job& operator=(const Job&) = delete;
			Job(Job&&) = default;
			Job& operator=(Job&&) = default;
			void operator()()
			{
				if (!func)
				{
					Pitaya::Log::Warning("{} Job Is Empty!", name);
					return;
				}

				if (trace)
					Pitaya::Log::Info("{} Job Start!", name);

				// invoke task func
				func();

				if (trace)
					Pitaya::Log::Info("{} Job Over!", name);
			}

		private:
			std::function<void()> func;
			eastl::string name;
			bool trace = false;
		};

	private:
		TaskScheduler() = default;
		~TaskScheduler() = default;

	public:
		TaskScheduler(const TaskScheduler&) = delete;
		TaskScheduler& operator=(const TaskScheduler&) = delete;
		TaskScheduler(TaskScheduler&&) = delete;
		TaskScheduler& operator=(TaskScheduler&&) = delete;

	private:
		bool Initialize();
		void Release();
		bool Startup();
		void Shutdown();

	private:
		bool AddJobThread();

	public:
		void TuneThreadPool(Pitaya::Core::PassKey<Pitaya::Engine::Engine>);

	public:
		inline void PostJob(std::function<void()> func, eastl::string_view name = "Unknown", bool trace = true)
		{
			if (trace)
				Pitaya::Log::Info("Posting job {}", name);

			{
				std::lock_guard<std::mutex> lock(mutex);
				// Running jobs may still enqueue dependencies while the pool drains.
				if (!isRunning.load(std::memory_order_acquire) && busyThreads == 0 && jobs.empty())
					return;

				jobs.emplace(std::move(func), name, trace);
				retireRequested = false;
			}
			cond.notify_one();
		}

	private:
		inline static void JobThreadEntry(void* task, void*)
		{
			static_cast<Pitaya::Task::TaskScheduler*>(task)->JobThread();
		}
		inline void JobThread()
		{
			std::unique_lock lock(mutex);
			while (true)
			{
				cond.wait(lock, [this] { return !jobs.empty() || retireRequested || !isRunning.load(std::memory_order_acquire); });
				if (jobs.empty())
				{
					if (retireRequested)
					{
						retireRequested = false;
						retiredThread = Pitaya::Core::Thread::GetCurrentThreadId();
					}
					return;
				}

				// Run the job and destroy its captures outside the queue lock.
				{
					Job job = std::move(jobs.front());
					jobs.pop();
					++busyThreads;
					lock.unlock();
					job();
				}
				lock.lock();
				--busyThreads;
			}
		}

	private:
		inline static constexpr size_t MinThreadCount = 2;
		inline static constexpr size_t GrowThreshold = 2;
		inline static constexpr size_t ShrinkThreshold = 10;
		inline static constexpr std::chrono::seconds TuneInterval{ 3 };

	private:
		bool retireRequested = false;
		size_t busyThreads = 0;
		size_t threadSerial = 0;
		size_t busyChecks = 0;
		size_t idleChecks = 0;
		size_t maxThreadCount = MinThreadCount;
		std::chrono::steady_clock::time_point nextTuneTime = {};

		mutable std::mutex mutex;
		std::condition_variable cond;
		std::atomic<bool> isRunning = false;
		std::queue<Job> jobs;
		eastl::vector<Pitaya::Core::Thread::Identifier> jobThreads; // Only the main thread changes the pool size and the tuning schedule.
		Pitaya::Core::Thread::Identifier retiredThread = Pitaya::Core::Thread::Identifier::Invalid;
	};
}
