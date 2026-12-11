#pragma once

#include<Physics/Common/PhysicsCommandType.h>
#include<Physics/Specific/BodyDescription.h>

#include<cstdint>

namespace Pitaya::Physics
{
    struct CreateBodyCommand
    {
        inline static constexpr const PhysicsCommandType Type = PhysicsCommandType::CreateBody;

        uint64_t RequestId = 0;
        BodyDescription Description;
    };
}
