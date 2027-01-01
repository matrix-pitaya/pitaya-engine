#pragma once

#include<Engine/API/def.h>

namespace Pitaya::Engine
{
	// MSVC /EHsc otherwise assumes this C-linkage call cannot throw into the launcher.
	extern "C" ENGINE_API int ENGINE_CALL Execute(int argc, char** argv) noexcept(false);
	extern "C" ENGINE_API void ENGINE_CALL Terminate();
}
