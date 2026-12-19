#pragma once

#include<cstddef>
#include<mimalloc.h>
#include<new>

namespace Pitaya::Core
{
    struct EASTLAllocator
    {
    public:
        constexpr EASTLAllocator() noexcept = default;
        constexpr explicit EASTLAllocator(const char*) noexcept {}
        constexpr EASTLAllocator(const EASTLAllocator&, const char*) noexcept {}

    public:
        constexpr bool operator==(const EASTLAllocator&) const noexcept
        {
            return true;
        }

    public:
        inline void* allocate(std::size_t size, int = 0)
        {
            if (auto* memory = mi_malloc(size))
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
            mi_free(memory);
        }

    public:
        constexpr const char* get_name() const noexcept
        {
            return "EASTL";
        }
        constexpr void set_name(const char*) noexcept {}

    public:
        static inline EASTLAllocator* GetDefaultAllocator() noexcept
        {
            // EASTL expects a pointer. The adapter stores no allocation state.
            static constinit EASTLAllocator allocator;
            return &allocator;
        }
    };
}

#define EASTLAllocatorType Pitaya::Core::EASTLAllocator
#define EASTLAllocatorDefault Pitaya::Core::EASTLAllocator::GetDefaultAllocator
