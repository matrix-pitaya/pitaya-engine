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
		};
		struct Lifecycle
		{
			friend class Pitaya::Engine::Module<TaskScheduler>;
		private:
			static bool Initialize(TaskScheduler* taskScheduler)
			{
				return taskScheduler->Initialize();
			}
			static void Release(TaskScheduler* taskScheduler)
			{
				taskScheduler->Release();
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

	public:
		void TuneThreadPool(Pitaya::Core::PassKey<Pitaya::Engine::Engine>);

	public:
		inline void PostJob(std::function<void()> func, eastl::string_view name = "Unknown", bool trace = true)
		{
			if (trace)
				Pitaya::Log::Info("{} Job is Posted!", name);

			{
				std::lock_guard<std::mutex> lock(mutex);
				jobs.emplace(std::move(func), name, trace);
			}
			cond.notify_one();
		}

	private:
		inline static void BootstrapJobThread(void* task, void*)
		{
			static_cast<Pitaya::Task::TaskScheduler*>(task)->JobThread();
		}
		inline void JobThread()
		{
			while (true)
			{
				Job job;
				{
					std::unique_lock<std::mutex> lock(mutex);
					cond.wait(lock, [this] { return !jobs.empty() || !isRunning.load(std::memory_order_acquire); });
					if (!isRunning.load(std::memory_order_acquire) && jobs.empty()) { break; }
					job = std::move(jobs.front());
					jobs.pop();
				}
				job();
			}
		}

	private:
		mutable std::mutex mutex;
		std::condition_variable cond;
		std::atomic<bool> isRunning = false;
		std::queue<Job> jobs;
		eastl::vector<Pitaya::Core::Thread::Identifier> jobThreads;
	};
}
