#pragma once

#include<cstdint>

namespace Pitaya::Runtime
{
	struct ManagedMemoryStats
	{
		uint64_t UsedBytes = 0;
		uint64_t HeapBytes = 0;
		uint64_t Collections = 0; // Cumulative collections of the oldest generation.
	};
}
