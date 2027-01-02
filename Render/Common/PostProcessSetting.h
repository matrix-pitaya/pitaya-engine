#pragma once

#include<Render/Common/PostProcessStep.h>
#include<eastl/vector.h>
#include<utility>

namespace Pitaya::Render
{
    struct PostProcessSetting
    {
        eastl::vector<PostProcessStep> Steps;

        inline void AddStep(const PostProcessStep& step)
        {
            Steps.push_back(step);
        }
        inline void AddStep(const PostProcessStep& step, size_t index)
        {
            if (index >= Steps.size())
                Steps.push_back(step);
            else
                Steps.insert(Steps.begin() + index, step);
        }
        inline void RemoveStep()
        {
            if (!Steps.empty())
                Steps.pop_back();
        }
        inline void RemoveStep(size_t index)
        {
            if (index >= Steps.size())
                RemoveStep();
            else
                Steps.erase(Steps.begin() + index);
        }
        inline void SwapSteps(size_t indexA, size_t indexB) noexcept
        {
            if (indexA < Steps.size() && indexB < Steps.size())
                std::swap(Steps[indexA], Steps[indexB]);
        }
        inline void Clear() noexcept
        {
            Steps.clear();
        }
    };
}
