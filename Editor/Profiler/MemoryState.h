#pragma once

#include<Runtime/Common/ManagedMemoryStats.h>

#include<array>
#include<cstddef>

namespace Pitaya::Editor
{
	struct MemoryState
	{
		struct Usage
		{
			std::size_t Current = 0;
			std::size_t Peak = 0;
		};

		Usage WorkingSet;
		Usage ProcessCommit;
		Usage MimallocCommit;
		Usage MimallocReserved;
		Usage ImGuiCapacity;
		std::size_t ImGuiLiveBlocks = 0;
		std::size_t ImGuiFrameAllocations = 0;
		std::size_t ImGuiFrameFrees = 0;
		Pitaya::Runtime::ManagedMemoryStats Managed;

		std::array<float, 120> CommitHistoryMiB = {};
		int HistoryCount = 0;
		int HistoryOffset = 0;

		inline static constexpr double BytesPerMiB = 1024.0 * 1024.0;
	};
}
