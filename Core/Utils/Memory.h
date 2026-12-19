#pragma once

#include<Core/Utils/Type.h>
#include<mimalloc.h>

namespace Pitaya::Core
{
	template<StringType String = eastl::string>
	inline String ReadMemoryState() noexcept
	{
		String message;
		mi_stats_print_out([](const char* message, void* arg)
			{
				if (message == nullptr || arg == nullptr) { return; }
				auto* str = static_cast<String*>(arg);
				str->append(message);
			}, &message);
		return message;
	}
}
