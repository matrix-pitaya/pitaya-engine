#pragma once

#include<Core/Utils/Type.h>

#include<concepts>
#include<eastl/string.h>
#include<eastl/string_view.h>
#include<string>
#include<string_view>

namespace Pitaya::Core
{
    template<STDStringOrView T>
    inline constexpr T EASTL2STD(eastl::string_view value) noexcept(std::same_as<T, std::string_view>)
    {
        return value.empty() ? T{} : T(value.data(), value.size());
    }

    template<EASTLStringOrView T>
    inline constexpr T STD2EASTL(std::string_view value) noexcept(std::same_as<T, eastl::string_view>)
    {
        return value.empty() ? T{} : T(value.data(), value.size());
    }
}
