#pragma once

#include<Render/Common/PostProcessStep.h>
#include<array>
#include<utility>

namespace Pitaya::Render
{
    struct PostProcessSetting
    {
		inline static constexpr const uint8_t MAX_STEPS = 8; // TODO Remove the eight-step limit while avoiding per-frame allocations and keeping transfers between threads safe.

        std::array<PostProcessStep, MAX_STEPS> Steps = {};
        uint32_t StepCount = 0;

        inline void AddStep(const PostProcessStep& step)   // Append a step.
        {
            if (StepCount >= MAX_STEPS) { return; }
            Steps[StepCount++] = step;
        }
        inline void AddStep(const PostProcessStep& step, uint32_t index) // Insert at the requested index or append if it is out of range.
        {
            if (StepCount >= MAX_STEPS) { return; }
            if (index > StepCount) { AddStep(step); return; }
            for (uint8_t i = StepCount; i > index; --i) // Shift the steps from index onward one slot to the right.
            {
                Steps[i] = Steps[i - 1];
            }
            Steps[index] = step;
            StepCount++;
        }
        inline void RemoveStep()    // Remove the last step.
        {
            if (StepCount == 0) { return; }
            StepCount--;
        }
        inline void RemoveStep(uint32_t index)   // Remove the selected step or the last one if the index is out of range.
        {
            if (index >= StepCount) { RemoveStep(); return; }
            for (uint8_t i = index; i < StepCount - 1; ++i)     // Shift the remaining steps left to fill the gap.
            {
                Steps[i] = Steps[i + 1];
            }
            StepCount--;
        }
        inline void SwapSteps(uint32_t indexA, uint32_t indexB) noexcept  // Swap two steps.
        {
            if (indexA < StepCount && indexB < StepCount)
            {
                std::swap(Steps[indexA], Steps[indexB]);
            }
        }
        inline void Clear() noexcept    // Clear all steps.
        {
            StepCount = 0;
        }
    };
}
