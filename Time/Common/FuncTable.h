#pragma once

#include<Context/Context.h>
#include<stdexcept>
#include<cstdint>

namespace Pitaya::Engine
{
	template<>
	struct FuncTable<Pitaya::Time::Chronometer>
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
			if (!Ondelta) { throw std::runtime_error("FuncTable miss [Time::delta] Function!"); }	
			if (!OnFixedDelta) { throw std::runtime_error("FuncTable miss [Time::fixedDelta] Function!"); }
			if (!OnUnscaledDelta) { throw std::runtime_error("FuncTable miss [Time::UnscaledDelta] Function!"); }
			if (!OnTimeScale) { throw std::runtime_error("FuncTable miss [Time::TimeScale] Function!"); }
			if (!OnFramerate) { throw std::runtime_error("FuncTable miss [Time::Framerate] Function!"); }
			if (!OnSeconds) { throw std::runtime_error("FuncTable miss [Time::Seconds] Function!"); }
			if (!OnMilliseconds) { throw std::runtime_error("FuncTable miss [Time::Milliseconds] Function!"); }
			return true;
		}
		inline void Nullify() noexcept
		{
			Ondelta = nullptr;
			OnFixedDelta = nullptr;
			OnUnscaledDelta = nullptr;
			OnTimeScale = nullptr;
			OnFramerate = nullptr;
			OnSeconds = nullptr;
			OnMilliseconds = nullptr;
		}

	public:
		inline float InvokeOndelta() const noexcept
		{
			return Ondelta();
		}
		inline float InvokeOnFixedDelta() const noexcept
		{
			return OnFixedDelta();
		}
		inline float InvokeOnUnscaledDelta() const noexcept
		{
			return OnUnscaledDelta();
		}
		inline float InvokeOnTimeScale() const noexcept
		{
			return OnTimeScale();
		}
		inline float InvokeOnFramerate() const noexcept
		{
			return OnFramerate();
		}
		inline double InvokeOnSeconds() const noexcept
		{
			return OnSeconds();
		}
		inline int64_t InvokeOnMilliseconds() const noexcept
		{
			return OnMilliseconds();
		}

	private:
		float (ENGINE_CALL *Ondelta)() noexcept = nullptr;
		float (ENGINE_CALL *OnFixedDelta)() noexcept = nullptr;
		float (ENGINE_CALL *OnUnscaledDelta)() noexcept = nullptr;
		float (ENGINE_CALL *OnTimeScale)() noexcept = nullptr;
		float (ENGINE_CALL *OnFramerate)() noexcept = nullptr;
		double (ENGINE_CALL *OnSeconds)() noexcept = nullptr;
		int64_t (ENGINE_CALL*OnMilliseconds)() noexcept = nullptr;
	};
}

namespace Pitaya::Time
{
	inline float delta() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Time::Chronometer>().InvokeOndelta();
	}
	inline float fixedDelta() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Time::Chronometer>().InvokeOnFixedDelta();
	}
	inline float UnscaledDelta() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Time::Chronometer>().InvokeOnUnscaledDelta();
	}
	inline float TimeScale() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Time::Chronometer>().InvokeOnTimeScale();
	}
	inline float Framerate() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Time::Chronometer>().InvokeOnFramerate();
	}
	inline double Seconds() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Time::Chronometer>().InvokeOnSeconds();
	}
	inline int64_t Milliseconds() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Time::Chronometer>().InvokeOnMilliseconds();
	}
}
