#include<Editor/Profiler/Profiler.h>
#include<Core/Allocate/Allocate.h>
#include<Editor/GUI/ImGui/imgui.h>
#include<Runtime/Common/FuncTable.h>

#include<mimalloc-stats.h>
#include<utility>

void* Pitaya::Editor::Profiler::ImGuiAllocator::Allocate(std::size_t size, void*) noexcept
{
	void* block = Pitaya::Core::Allocate(size);
	if (!block)
		return nullptr;

	const auto bytes = mi_usable_size(block);
	const auto current = CurrentBytes.fetch_add(bytes, std::memory_order_relaxed) + bytes;
	auto peak = PeakBytes.load(std::memory_order_relaxed);
	while (current > peak && !PeakBytes.compare_exchange_weak(peak, current, std::memory_order_relaxed))
	{
		// Another allocation may have raised the peak.
	}
	Allocations.fetch_add(1, std::memory_order_relaxed);
	return block;
}
void Pitaya::Editor::Profiler::ImGuiAllocator::Free(void* block, void*) noexcept
{
	if (!block)
		return;

	CurrentBytes.fetch_sub(mi_usable_size(block), std::memory_order_relaxed);
	Frees.fetch_add(1, std::memory_order_relaxed);
	Pitaya::Core::Free(block);
}

bool Pitaya::Editor::Profiler::Initialize()
{
	// Install before CreateContext and keep the same allocator for late ImVector destruction.
	ImGui::SetAllocatorFunctions(ImGuiAllocator::Allocate, ImGuiAllocator::Free);
	return true;
}
void Pitaya::Editor::Profiler::Release()
{
	memory = {};
	previousImGuiAllocations = 0;
	previousImGuiFrees = 0;
	nextMemorySample = {};
}
void Pitaya::Editor::Profiler::BeginFrame()
{
	front.Reset();

	// Sample before building the next UI, including the previous draw buffer copies.
	const auto frees = ImGuiAllocator::Frees.load(std::memory_order_relaxed);
	const auto allocations = ImGuiAllocator::Allocations.load(std::memory_order_relaxed);
	if (previousImGuiAllocations != 0)
	{
		memory.ImGuiFrameAllocations = allocations - previousImGuiAllocations;
		memory.ImGuiFrameFrees = frees - previousImGuiFrees;
	}
	previousImGuiAllocations = allocations;
	previousImGuiFrees = frees;
	memory.ImGuiLiveBlocks = allocations - frees;
	memory.ImGuiCapacity.Current = ImGuiAllocator::CurrentBytes.load(std::memory_order_relaxed);
	memory.ImGuiCapacity.Peak = ImGuiAllocator::PeakBytes.load(std::memory_order_relaxed);
}
void Pitaya::Editor::Profiler::EndFrame()
{
	std::swap(front, back);
}
const Pitaya::Editor::MemoryState& Pitaya::Editor::Profiler::GetMemoryState() noexcept
{
	const auto now = std::chrono::steady_clock::now();
	if (now < nextMemorySample)
		return memory;

	nextMemorySample = now + std::chrono::milliseconds(500);
	memory.Managed = Pitaya::Runtime::GetManagedMemoryStats();
	mi_process_info(nullptr, nullptr, nullptr, &memory.WorkingSet.Current, &memory.WorkingSet.Peak,
		&memory.ProcessCommit.Current, &memory.ProcessCommit.Peak, nullptr);

	// The Release allocator tracks OS memory even when per-allocation counters are disabled.
	mi_stats_t_decl(stats);
	if (!mi_stats_get(&stats))
	{
		memory.MimallocCommit = {};
		memory.MimallocReserved = {};
		return memory;
	}

	const auto readUsage = [](const mi_stat_count_t& counter) noexcept -> MemoryState::Usage
	{
		if (counter.current < 0 || counter.peak <= 0)
			return {};

		return { static_cast<std::size_t>(counter.current), static_cast<std::size_t>(counter.peak) };
	};
	memory.MimallocCommit = readUsage(stats.committed);
	memory.MimallocReserved = readUsage(stats.reserved);

	if (memory.MimallocCommit.Peak != 0)
	{
		const int capacity = static_cast<int>(memory.CommitHistoryMiB.size());
		const int index = (memory.HistoryOffset + memory.HistoryCount) % capacity;
		memory.CommitHistoryMiB[index] = static_cast<float>(memory.MimallocCommit.Current / MemoryState::BytesPerMiB);
		if (memory.HistoryCount < capacity)
			++memory.HistoryCount;
		else
			memory.HistoryOffset = (memory.HistoryOffset + 1) % capacity;
	}
	return memory;
}
