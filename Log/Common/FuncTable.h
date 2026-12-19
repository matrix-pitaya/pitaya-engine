#pragma once

#include<Context/Context.h>
#include<Core/Utils/Eastl-Std-Transformer.h>
#include<Core/Utils/Type.h>
#include<Log/Common/LogLevel.h>

#include<eastl/string.h>
#include<eastl/string_view.h>

#include<utility>
#include<format>
#include<stdexcept>
#include<string>
#include<string_view>

namespace Pitaya::Engine
{
	template<>
	struct FuncTable<Pitaya::Log::Logger>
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
			if (!OnLog) { throw std::runtime_error("Delegates miss [Log::Log] Function!"); }
			return true;
		}
		inline void Nullify() noexcept
		{
			OnLog = nullptr;
		}

	public:
		inline void InvokeOnLog(Pitaya::Log::LogLevel level, eastl::string_view info) noexcept
		{
			OnLog(level, info);
		}

	private:
		void (ENGINE_CALL *OnLog)(Pitaya::Log::LogLevel, eastl::string_view) noexcept = nullptr;
	};
}

template<>
struct std::formatter<eastl::string_view, char> : std::formatter<std::string_view, char>
{
	template<typename FormatContext>
	inline auto format(eastl::string_view value, FormatContext& context) const
	{
		return std::formatter<std::string_view, char>::format(Pitaya::Core::EastlToStd<std::string_view>(value), context);
	}
};

template<>
struct std::formatter<eastl::string, char> : std::formatter<eastl::string_view, char> {};

namespace Pitaya::Log
{
	inline void Write(Pitaya::Log::LogLevel level, eastl::string_view info) noexcept
	{
		Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Log::Logger>().InvokeOnLog(level, info);
	}
	inline void Write(Pitaya::Log::LogLevel level, const Pitaya::Core::StdStringOrView auto& info) noexcept
	{
		Write(level, Pitaya::Core::StdToEastl<eastl::string_view>(info));
	}
	template<typename... Args>
	inline void Write(Pitaya::Log::LogLevel level, std::format_string<Args...> fmt, Args&&... args) noexcept
	{
		char buffer[1024] = {};
		auto result = std::format_to_n(buffer, sizeof(buffer), fmt, std::forward<Args>(args)...);
		const auto length = static_cast<size_t>(result.size);
		if (length < sizeof(buffer))
		{
			Write(level, eastl::string_view(buffer, length));
		}
		else
		{
			Write(level, std::format(fmt, std::forward<Args>(args)...));
		}
	}

	inline void Info(eastl::string_view info) noexcept
	{
		Write(Pitaya::Log::LogLevel::Info, info);
	}
	inline void Info(const Pitaya::Core::StdStringOrView auto& info) noexcept
	{
		Write(Pitaya::Log::LogLevel::Info, info);
	}
	template<typename... Args>
	inline void Info(std::format_string<Args...> fmt, Args&&... args) noexcept
	{
		Write(Pitaya::Log::LogLevel::Info, fmt, std::forward<Args>(args)...);
	}

	inline void Debug(eastl::string_view info) noexcept
	{
		Write(Pitaya::Log::LogLevel::Debug, info);
	}
	inline void Debug(const Pitaya::Core::StdStringOrView auto& info) noexcept
	{
		Write(Pitaya::Log::LogLevel::Debug, info);
	}
	template<typename... Args>
	inline void Debug(std::format_string<Args...> fmt, Args&&... args) noexcept
	{
		Write(Pitaya::Log::LogLevel::Debug, fmt, std::forward<Args>(args)...);
	}

	inline void Warning(eastl::string_view info) noexcept
	{
		Write(Pitaya::Log::LogLevel::Warning, info);
	}
	inline void Warning(const Pitaya::Core::StdStringOrView auto& info) noexcept
	{
		Write(Pitaya::Log::LogLevel::Warning, info);
	}
	template<typename... Args>
	inline void Warning(std::format_string<Args...> fmt, Args&&... args) noexcept
	{
		Write(Pitaya::Log::LogLevel::Warning, fmt, std::forward<Args>(args)...);
	}

	inline void Error(eastl::string_view info) noexcept
	{
		Write(Pitaya::Log::LogLevel::Error, info);
	}
	inline void Error(const Pitaya::Core::StdStringOrView auto& info) noexcept
	{
		Write(Pitaya::Log::LogLevel::Error, info);
	}
	template<typename... Args>
	inline void Error(std::format_string<Args...> fmt, Args&&... args) noexcept
	{
		Write(Pitaya::Log::LogLevel::Error, fmt, std::forward<Args>(args)...);
	}
}
