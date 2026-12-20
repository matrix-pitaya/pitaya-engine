#pragma once

#include<Context/Context.h>
#include<eastl/string_view.h>
#include<functional>
#include<utility>
#include<stdexcept>

namespace Pitaya::Engine
{
	template<>
	struct FuncTable<Pitaya::Task::TaskScheduler>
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

	public:
		inline bool Verify() const
		{
			if (!OnPostJob) { throw std::runtime_error("FuncTable miss [Task::PostJob] Function!"); }
			return true;
		}
		inline void Nullify() noexcept
		{
			OnPostJob = nullptr;
		}

	public:
		void InvokeOnPostJob(std::function<void()> func, eastl::string_view name, bool trace = true) noexcept
		{
			OnPostJob(std::move(func), name, trace);
		}

	private:
		void (ENGINE_CALL *OnPostJob)(std::function<void()>, eastl::string_view, bool) noexcept = nullptr;
	};
}

namespace Pitaya::Task
{
	inline void PostJob(std::function<void()> func, eastl::string_view name, bool trace = true)
	{
		Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Task::TaskScheduler>().InvokeOnPostJob(std::move(func), name, trace);
	}
}
