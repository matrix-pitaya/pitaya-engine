#pragma once

#include<cstdint>

#define MODULE(Namespace, Type) namespace Namespace { class Type; }
#include<Context/Common/ModuleList.inc>
#undef MODULE

namespace Pitaya::Engine
{
    enum class ModuleTag : uint8_t
    {
#define MODULE(Namespace, Type) Type,
#include<Context/Common/ModuleList.inc>
#undef MODULE
        Invalid
    };

    inline constexpr const char* ToString(ModuleTag tag) noexcept
    {
        switch (tag)
        {
#define MODULE(Namespace, Type) case ModuleTag::Type: return #Type;
#include<Context/Common/ModuleList.inc>
#undef MODULE

            case ModuleTag::Invalid:
                return "Invalid";

            default:
                return "Unknown";
        }
    }

    template<typename T>
    struct ModuleTraits;

#define MODULE(Namespace, Type)                   \
    template<> struct ModuleTraits<Namespace::Type>      \
    {                                                    \
        static constexpr ModuleTag Tag = ModuleTag::Type; \
    };
#include<Context/Common/ModuleList.inc>
#undef MODULE

    template<typename T>
    concept ModuleTypeTraits = requires { ModuleTraits<T>::Tag; };
}
