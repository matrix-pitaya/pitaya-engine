#pragma once

#include<cstddef>
#include<cstring>
#include<string_view>

namespace Pitaya::Game
{
	struct Script
	{
    public:
        inline std::string_view GetScriptTypeName() const noexcept
        {
            return className;
        }
        inline bool SetScriptTypeName(std::string_view name) noexcept
        {
            if (name.size() >= MAX_STR_SIZE || name.find('\0') != std::string_view::npos) { return false; }

            if (!name.empty()) { std::memmove(className, name.data(), name.size()); }
            className[name.size()] = '\0';
            return true;
        }

    public:
        inline static constexpr std::size_t MAX_STR_SIZE = 128;

    private:
        char className[MAX_STR_SIZE] = {};
    };
}
