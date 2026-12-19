#pragma once

#include<Core/Utils/Type.h>

#include<concepts>
#include<eastl/string.h>
#include<eastl/string_view.h>
#include<string>
#include<string_view>

namespace Pitaya::Core
{
    template<StdStringOrView T>
    inline constexpr T EastlToStd(eastl::string_view value) noexcept(std::same_as<T, std::string_view>)
    {
        return value.empty() ? T{} : T(value.data(), value.size());
    }

    template<EastlStringOrView T>
    inline constexpr T StdToEastl(std::string_view value) noexcept(std::same_as<T, eastl::string_view>)
    {
        return value.empty() ? T{} : T(value.data(), value.size());
    }
}
