#pragma once

#include<Core/Utils/Type.h>
#include<eastl/string_view.h>
#include<cstdint>

namespace Pitaya::Log
{
	enum class LogLevel : uint8_t
	{
		Info,
		Warning,
		Error,
		Debug
	};

	inline constexpr const char* GetLogLevelName(LogLevel logLevel) noexcept
	{
		switch (logLevel)
		{
			case LogLevel::Info:		return "Info";
			case LogLevel::Warning:		return "Warning";
			case LogLevel::Error:		return "Error";
			case LogLevel::Debug:		return "Debug";
			default:					return "unknwon";
		}
	}

	template<Pitaya::Core::StringViewType StringView = eastl::string_view>
	inline constexpr StringView ToString(LogLevel logLevel) noexcept
	{
		return GetLogLevelName(logLevel);
	}
}
