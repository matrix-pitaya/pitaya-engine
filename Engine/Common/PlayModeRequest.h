#pragma once

#include<cstdint>

namespace Pitaya::Engine
{
	enum class PlayModeRequest : uint8_t
	{
		None,
		Play,
		Pause,
		Resume,
		Stop,
	};
}
