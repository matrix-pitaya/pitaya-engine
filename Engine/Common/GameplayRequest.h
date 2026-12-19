#pragma once

#include<cstdint>

namespace Pitaya::Engine
{
	enum class GameplayRequest : uint8_t
	{
		None,
		Play,
		Pause,
		Resume,
		Stop,
	};
}
