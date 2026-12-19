#pragma once

#include<eastl/functional.h>
#include<functional>
#include<cstdint>
#include<atomic>

namespace Pitaya::Core
{
    struct UID
    {
        constexpr UID(uint64_t uid = 0) noexcept
            : value(uid) {}

        constexpr bool operator==(const UID& other) const noexcept
        { 
            return value == other.value;
        }
        constexpr bool operator!=(const UID& other) const noexcept
        { 
            return value != other.value;
        }
        constexpr bool operator<(const UID& other) const noexcept
        { 
            return value < other.value; 
        } 

        explicit constexpr operator bool() const noexcept
        {
            return value != 0;
        }
        constexpr operator uint64_t() const noexcept
        {
            return value;
        }
        constexpr UID& operator=(uint64_t value) noexcept
        {
            this->value = value;
            return *this;
        }

    public:
        [[nodiscard]]
        static UID Next() noexcept
        { 
            static std::atomic<uint64_t> uid{1};
            return UID(uid.fetch_add(1, std::memory_order_relaxed));
        }

    public:
        static const UID Invalid;

    private:
        uint64_t value = 0;
    };

    inline constexpr const UID UID::Invalid = UID(0);
}

namespace std
{
    template <>
    struct hash<::Pitaya::Core::UID>
    {
        size_t operator()(const ::Pitaya::Core::UID& uid) const noexcept
        {
            return static_cast<size_t>(static_cast<uint64_t>(uid));
        }
    };
}

namespace eastl
{
    template <>
    struct hash<Pitaya::Core::UID> : std::hash<Pitaya::Core::UID> {};
}
