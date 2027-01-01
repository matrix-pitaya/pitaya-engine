#pragma once

#include<cstdint>

namespace Pitaya::Asset
{
    enum class AssetStatus : uint8_t
    {
        Unloaded,
        Loading,
        Loaded,
        Failed,
        Unloading,
        Invalid
    };

    enum class RenderResourceState : uint8_t
    {
        Uninitialized,
        Pending,
        Resident,
        Failed,
        Releasing,

        Invalid
    };
}
