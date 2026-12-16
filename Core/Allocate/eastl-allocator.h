#pragma once

#include<Core/Allocate/Allocate.h>

namespace Pitaya::Core
{
    struct eastl_allocator
    {
    public:
        constexpr eastl_allocator() noexcept = default;
        constexpr explicit eastl_allocator(const char*) noexcept {}
        constexpr eastl_allocator(const eastl_allocator&, const char*) noexcept {}

    public:
        constexpr bool operator==(const eastl_allocator&) const noexcept
        {
            return true;
        }

    public:
        inline void* allocate(std::size_t size, int = 0)
        {
            if (auto* memory = Pitaya::Core::Allocate(size))
                return memory;

            throw std::bad_alloc();
        }
        inline void* allocate(std::size_t size, std::size_t alignment, std::size_t offset, int = 0)
        {
            if (auto* memory = mi_malloc_aligned_at(size, alignment, offset))
                return memory;

            throw std::bad_alloc();
        }
        inline void deallocate(void* memory, std::size_t) noexcept
        {
            Pitaya::Core::Free(memory);
        }

    public:
        constexpr const char* get_name() const noexcept
        {
            return "EASTL";
        }
        constexpr void set_name(const char*) noexcept {}

    public:
        static inline eastl_allocator* get_default_allocator() noexcept
        {
            // EASTL expects a pointer. The adapter stores no allocation state.
            static constinit eastl_allocator allocator;
            return &allocator;
        }
    };
}

#define EASTLAllocatorType Pitaya::Core::eastl_allocator
#define EASTLAllocatorDefault Pitaya::Core::eastl_allocator::get_default_allocator
