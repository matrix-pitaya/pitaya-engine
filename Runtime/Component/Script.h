#pragma once

#include<eastl/string_view.h>
#include<array>
#include<cstddef>
#include<cstring>

namespace Pitaya::Runtime
{
	struct Script
	{
    public:
        inline eastl::string_view GetScriptTypeName() const noexcept
        {
            return className.data();
        }
        inline bool SetScriptTypeName(eastl::string_view name) noexcept
        {
            if (name.size() >= MAX_STR_SIZE || name.find('\0') != eastl::string_view::npos) { return false; }

            if (!name.empty()) { std::memmove(className.data(), name.data(), name.size()); }
            className[name.size()] = '\0';
            return true;
        }

    public:
        inline static constexpr std::size_t MAX_STR_SIZE = 128;

    private:
        std::array<char, MAX_STR_SIZE> className = {};
    };
}
