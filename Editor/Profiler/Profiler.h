#pragma once

#include<Editor/Profiler/FrameState.h>
#include<Editor/Profiler/MemoryState.h>

#include<atomic>
#include<chrono>

namespace Pitaya::Editor
{
	class Editor;
	class Profiler
	{
		friend class Editor;
	private:
		struct ImGuiAllocator
		{
			static void* Allocate(std::size_t size, void*) noexcept;
			static void Free(void* block, void*) noexcept;

			// ImGui buffers can outlive the context and the editor's profiler.
			inline static std::atomic<std::size_t> CurrentBytes = 0;
			inline static std::atomic<std::size_t> PeakBytes = 0;
			inline static std::atomic<std::size_t> Allocations = 0;
			inline static std::atomic<std::size_t> Frees = 0;
		};

	private:
		Profiler() = default;
		~Profiler() = default;

	public:
		Profiler(const Profiler&) = delete;
		Profiler& operator=(const Profiler&) = delete;
		Profiler(Profiler&&) = delete;
		Profiler& operator=(Profiler&&) = delete;

	private:
		bool Initialize();
		void Release();
		void BeginFrame();
		void EndFrame();

	public:
		inline void SetTimeState(TimeState timeState) noexcept
		{
			front.Time = timeState;
		}
		inline TimeState GetTimeState() noexcept
		{
			return back.Time;
		}
		const MemoryState& GetMemoryState() noexcept;

	private:
		FrameState front;
		FrameState back;
		MemoryState memory;
		std::size_t previousImGuiAllocations = 0;
		std::size_t previousImGuiFrees = 0;
		std::chrono::steady_clock::time_point nextMemorySample = {};
	};
}
