#pragma once

#include<Core/Math/AABB.h>
#include<cstdint>

namespace Pitaya::Graphic
{
    struct SubMesh
    {
        uint32_t IndexCount = 0;
        uint32_t BaseIndex = 0;
        uint32_t BaseVertex = 0;
        uint32_t MaterialIndex = 0;
        Pitaya::Core::AABB BoundingBox;
    };
}
