#pragma once

#include<Core/Container/SlotMap.h>
#include<Physics/Specific/PhysicsBody.h>

#include<cstdint>

namespace Pitaya::Physics
{
    struct PhysicsBodyCreateResult
    {
        uint64_t RequestId = 0;
        Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle Handle;
    };
}
