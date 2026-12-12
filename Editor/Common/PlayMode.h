#pragma once

#include<cstdint>

namespace Pitaya::Editor
{
	enum class PlayMode : uint8_t
	{
		Edit = 0,
		Play,
		Paused
	};
}
