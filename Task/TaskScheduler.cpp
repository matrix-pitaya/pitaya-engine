#include<Task/TaskScheduler.h>
#include<Thread/Common/FuncTable.h>
#include<algorithm>
#include<cstdio>
#include<system_error>
#include<thread>

bool Pitaya::Task::TaskScheduler::Initialize()
{
	const size_t cpuCoreCount = std::thread::hardware_concurrency();
	maxThreadCount = std::max(MinThreadCount, cpuCoreCount / 2);
	jobThreads.reserve(maxThreadCount);
	return true;
}
void Pitaya::Task::TaskScheduler::Release()
{
	jobThreads.set_capacity(0);
	busyChecks = 0;
	idleChecks = 0;
}
bool Pitaya::Task::TaskScheduler::Startup()
{
	// Leave capacity for the main, log, render, physics and system threads.
	const size_t target = std::thread::hardware_concurrency() * 3 / 5;
	const size_t initialCount = std::clamp(target > 5 ? target - 5 : 0, MinThreadCount, maxThreadCount);

	isRunning.store(true, std::memory_order_release);
	for (size_t i = 0; i < initialCount; ++i)
	{
		if (!AddJobThread())
			return false;
	}
	nextTuneTime = std::chrono::steady_clock::now() + TuneInterval;
	return true;
}
void Pitaya::Task::TaskScheduler::Shutdown()
{
	{
		std::lock_guard lock(mutex);
		isRunning.store(false, std::memory_order_release);
		retireRequested = false;
	}
	cond.notify_all();
	// A worker that retired since the last check is still in jobThreads.
	for (auto threadId : jobThreads)
		Pitaya::Thread::JoinThread(threadId);
	jobThreads.clear();
	retiredThread = Pitaya::Core::Thread::Identifier::Invalid;
}
bool Pitaya::Task::TaskScheduler::AddJobThread()
{
	char name[32] = {};
	std::snprintf(name, sizeof(name), "JobThread_%zu", ++threadSerial);
	try
	{
		const auto id = Pitaya::Thread::RegisterThread(Pitaya::Thread::ThreadType::Job, name,
			&Pitaya::Task::TaskScheduler::JobThreadEntry, this, nullptr);
		if (id == Pitaya::Core::Thread::Identifier::Invalid)
			return false;

		jobThreads.push_back(id);
		return true;
	}
	catch (const std::system_error& error)
	{
		Pitaya::Log::Error("Failed to start {}: {}", name, error.what());
		return false;
	}
}
void Pitaya::Task::TaskScheduler::TuneThreadPool(Pitaya::Core::PassKey<Pitaya::Engine::Engine>)
{
	const auto now = std::chrono::steady_clock::now();
	if (now < nextTuneTime)
		return;

	std::unique_lock lock(mutex, std::try_to_lock);
	if (!lock.owns_lock() || !isRunning.load(std::memory_order_acquire))
		return;

	nextTuneTime = now + TuneInterval;
	// Reap the last worker before starting another one that could reuse its ID.
	if (retiredThread != Pitaya::Core::Thread::Identifier::Invalid)
	{
		if (Pitaya::Thread::GetThreadIsRunning(retiredThread))
			return;

		const auto id = std::exchange(retiredThread, Pitaya::Core::Thread::Identifier::Invalid);
		lock.unlock();
		Pitaya::Thread::UnregisterThread(id);
		jobThreads.erase_first_unsorted(id);
		return;
	}

	if (retireRequested)
		return;

	const size_t count = jobThreads.size();
	busyChecks = count < maxThreadCount && busyThreads == count && !jobs.empty() ? busyChecks + 1 : 0;
	idleChecks = count > MinThreadCount && busyThreads < count && jobs.empty() ? idleChecks + 1 : 0;
	if (busyChecks >= GrowThreshold)
	{
		busyChecks = 0;
		lock.unlock();
		AddJobThread();
	}
	else if (idleChecks >= ShrinkThreshold)
	{
		idleChecks = 0;
		retireRequested = true;
		lock.unlock();
		cond.notify_one();
	}
}
