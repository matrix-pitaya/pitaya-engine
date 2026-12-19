#pragma once

#include<Physics/Specific/BodyTransform.h>
#include<eastl/vector.h>
#include<cstdint>

namespace Pitaya::Physics
{
    struct PhysicsSnapshot
    {
        eastl::vector<BodyTransform> Prev;
        eastl::vector<BodyTransform> Curr;
        double StepCompletionTime = 0.0;
        uint32_t StepSequence = 0;
    };
}
