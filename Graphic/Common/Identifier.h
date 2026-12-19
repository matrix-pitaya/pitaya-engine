#pragma once

#include<Graphic/Common/GraphicResource.h>

#include<eastl/functional.h>
#include<cstdint>
#include<functional>
#include<type_traits>

namespace Pitaya::Graphic
{
    template<GraphicResource T>
	struct Identifier
	{
        constexpr Identifier(uint64_t value = 0) noexcept
            : value(value) {}

        template<GraphicResource U>
        constexpr Identifier(const Identifier<U>&) = delete;
        template<GraphicResource U>
        Identifier& operator=(const Identifier<U>&) = delete;
        template<GraphicResource U>
        constexpr Identifier(Identifier<U>&&) = delete;
        template<GraphicResource U>
        Identifier& operator=(Identifier<U>&&) = delete;

        template<GraphicResource U>
        constexpr Identifier<U> As() const noexcept
        {
            return Identifier<U>(this->value);
        }

        constexpr bool operator==(const Identifier& other) const noexcept
        {
            return value == other.value;
        }
        constexpr bool operator!=(const Identifier& other) const noexcept
        {
            return value != other.value;
        }
        constexpr bool operator<(const Identifier& other) const noexcept
        {
            return value < other.value;
        }

        template<GraphicResource U>
        constexpr bool operator==(const Identifier<U>&) const noexcept = delete;
        template<GraphicResource U>
        constexpr bool operator!=(const Identifier<U>&) const noexcept = delete;
        template<GraphicResource U>
        constexpr bool operator<(const Identifier<U>&) const noexcept = delete;
        

        explicit constexpr operator bool() const noexcept
        {
            return value != 0;
        }
        constexpr operator uint64_t() const noexcept
        {
            return value;
        }
        constexpr Identifier& operator=(uint64_t value) noexcept
        {
            this->value = value;
            return *this;
        }

    public:
        static const Identifier Invalid;

    private:
        uint64_t value = 0;
	};

    template <GraphicResource T>
    inline constexpr const Identifier<T> Identifier<T>::Invalid = Identifier(0);
}

namespace std
{
    template <::GraphicResource T>
    struct hash<::Pitaya::Graphic::Identifier<T>>
    {
        size_t operator()(const ::Pitaya::Graphic::Identifier<T>& GPUID) const noexcept
        {
            return static_cast<size_t>(static_cast<uint64_t>(GPUID));
        }
    };
}

namespace eastl
{
    template <::GraphicResource T>
    struct hash<Pitaya::Graphic::Identifier<T>> : std::hash<Pitaya::Graphic::Identifier<T>> {};
}
