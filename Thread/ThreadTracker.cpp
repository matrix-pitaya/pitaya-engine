#include<Thread/ThreadTracker.h>

bool Pitaya::Thread::ThreadTracker::Initialize()
{
	Current = { ThreadType::Main, "Main" };
	registry.Emplace(Pitaya::Core::Thread::GetCurrentThreadId(), ThreadContext{ .info = Current });
	return true;
}
void Pitaya::Thread::ThreadTracker::Release()
{
	for (auto& [id, context] : registry.Each())
	{
		// Logger joins its thread after ThreadTracker::Release.
		if (!context.thread.Joinable() || context.info.Type == ThreadType::Log)
			continue;

		Pitaya::Log::Warning("{} thread was not joined by its owner", context.info.Name);
		JoinThread(id);
	}
}

thread_local Pitaya::Thread::ThreadTracker::ThreadInfo Pitaya::Thread::ThreadTracker::Current;
