#include<Task/TaskScheduler.h>
#include<Thread/Common/FuncTable.h>
#include<algorithm>
#include<cstdio>

bool Pitaya::Task::TaskScheduler::Initialize()
{
	//获取CPU核心数量
	int cpuCoreCount = static_cast<int>(std::thread::hardware_concurrency());
	cpuCoreCount = cpuCoreCount == 0 ? 4 : cpuCoreCount;

	// Reserve capacity for the main, log, render, physics and system threads.
	const int target = static_cast<int>(cpuCoreCount * 0.6f) - 5;
	const int jobExecuterCount = std::clamp(target, 2, std::max(2, cpuCoreCount / 2));

	jobThreads.resize(jobExecuterCount);
	isRunning.store(true, std::memory_order_release);
	for (size_t i = 0; i < jobThreads.size(); i++)
	{
		char name[32] = {};
		std::snprintf(name, sizeof(name), "JobThread_%zu", i + 1);
		jobThreads[i] = Pitaya::Thread::RegisterThread(Pitaya::Thread::ThreadType::Job, name,
			&Pitaya::Task::TaskScheduler::BootstrapJobThread, this, nullptr);
	}
	return true;
}
void Pitaya::Task::TaskScheduler::Release()
{
	{
		std::lock_guard lock(mutex);
		isRunning.store(false, std::memory_order_release);
	}
	cond.notify_all();
	for (auto threadId : jobThreads) { Pitaya::Thread::UnregisterThread(threadId); }
	jobThreads.clear();
}
void Pitaya::Task::TaskScheduler::TuneThreadPool(Pitaya::Core::PassKey<Pitaya::Engine::Engine>)
{
	//TODO 根据忙线程数量动态调整线程池大小
}
