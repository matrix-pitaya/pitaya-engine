#pragma once

namespace Pitaya::Engine
{
    class Engine;

    // Modules with callable entries specialize this table.
    template<typename T>
    struct FuncTable
    {
        friend class Pitaya::Engine::Engine;

    private:
        FuncTable() = default;
        ~FuncTable() = default;

    public:
        FuncTable(const FuncTable&) = delete;
        FuncTable& operator=(const FuncTable&) = delete;
        FuncTable(FuncTable&&) = delete;
        FuncTable& operator=(FuncTable&&) = delete;

        constexpr bool Verify() const noexcept { return true; }
        constexpr void Nullify() noexcept {}
    };
}
