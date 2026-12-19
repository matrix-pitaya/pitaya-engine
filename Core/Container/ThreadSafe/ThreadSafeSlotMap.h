#pragma once

#include<eastl/vector.h>
#include<cstdint>
#include<limits>
#include<mutex>
#include<shared_mutex>
#include<utility>

namespace Pitaya::Core
{
    template<typename Item>
    class ThreadSafeSlotMap
    {
    public:
        struct Handle
        {
            friend class ThreadSafeSlotMap<Item>;
        public:
            constexpr Handle() noexcept
                : index(std::numeric_limits<uint32_t>::max()), generation(0) { }

        public:
            explicit operator bool() const noexcept
            {
                return index != std::numeric_limits<uint32_t>::max();
            }
            bool operator==(const Handle& other) const
            {
                return index == other.index && generation == other.generation;
            }
            bool operator!=(const Handle& other) const
            {
                return !(*this == other);
            }

        private:
            constexpr Handle(uint32_t index, uint32_t generation) noexcept
                : index(index), generation(generation) {}

        private:
            uint32_t index = 0;
            uint32_t generation = 0;

        public:
            static const Handle Invalid;
        };

    private:
        struct Slot
        {
            Item* Instance = nullptr;
            uint32_t Generation = 0;
        };

    public:
        ThreadSafeSlotMap() = default;
        ~ThreadSafeSlotMap()
        {
            Clear();
        }

    public:
        ThreadSafeSlotMap(const ThreadSafeSlotMap&) = delete;
        ThreadSafeSlotMap& operator=(const ThreadSafeSlotMap&) = delete;
        ThreadSafeSlotMap(ThreadSafeSlotMap&& other) = delete;
        ThreadSafeSlotMap& operator=(ThreadSafeSlotMap&& other) = delete;

    public:
        inline Handle Alloc()
        {
            std::unique_lock<std::shared_mutex> lock(_mutex);
            uint32_t index = 0;
            if (!freeIndices.empty())
            {
                index = freeIndices.back();
                freeIndices.pop_back();
            }
            else
            {
                index = static_cast<uint32_t>(slots.size());
                slots.emplace_back();
            }
            return Handle(index, slots[index].Generation);
        }
        template<typename... Args>
        inline bool Construct(Handle handle, Args&&... args)
        {
            std::unique_lock<std::shared_mutex> lock(_mutex);
            if (handle.index >= slots.size()) { return false; }

            Slot& slot = slots[handle.index];
            if (slot.Generation != handle.generation) { return false; }
            if (slot.Instance != nullptr) { return false; }

            try
            {
                slot.Instance = new Item(std::forward<Args>(args)...);
                return true;
            }
            catch (...)
            {
                if (slot.Instance)
                {
                    delete slot.Instance;
                    slot.Instance = nullptr;
                }
                return false;
            }
        }
        bool Attach(Handle handle, Item* ptr)
        {
            std::unique_lock<std::shared_mutex> lock(_mutex);
            if (handle.index >= slots.size()) { return false; }
            Slot& slot = slots[handle.index];
            if (slot.Generation != handle.generation) { return false; }
            if (slot.Instance != nullptr) { return false; }
            slot.Instance = ptr;
            return true;
        }
        inline bool Remove(Handle handle) noexcept
        {
            std::unique_lock<std::shared_mutex> lock(_mutex);
            if (handle.index >= slots.size()) { return false; }
            Slot& slot = slots[handle.index];
            if (slot.Generation != handle.generation) { return false; }
            if (slot.Instance)
            {
                delete slot.Instance;
                slot.Instance = nullptr;
            }
            slot.Generation++;
            freeIndices.push_back(handle.index);
            return true;
        }
        inline void Clear() noexcept
        {
            std::unique_lock<std::shared_mutex> lock(_mutex);

            for (auto& slot : slots)
            {
                if (slot.Instance)
                {
                    delete slot.Instance;
                    slot.Instance = nullptr;
                }
                slot.Generation++;
            }

            freeIndices.clear();
            freeIndices.reserve(slots.size());

            size_t i = slots.size();
            while (i > 0)
            {
                freeIndices.push_back(static_cast<uint32_t>(--i));
            }
        }
        inline Item* Get(Handle handle) const noexcept
        {
            std::shared_lock<std::shared_mutex> lock(_mutex);

            if (handle.index >= slots.size()) { return nullptr; }
            const Slot& slot = slots[handle.index];
            if (slot.Generation != handle.generation) { return nullptr; }
            return slot.Instance;
        }
        inline bool IsValid(Handle handle) const noexcept
        {
            std::shared_lock<std::shared_mutex> lock(_mutex);

            if (handle.index >= slots.size()) { return false; }
            const Slot& slot = slots[handle.index];
            return slot.Generation == handle.generation && slot.Instance != nullptr;
        }
        inline bool IsReserved(Handle handle) const noexcept
        {
            std::shared_lock<std::shared_mutex> lock(_mutex);
            if (handle.index >= slots.size()) { return false; }
            return slots[handle.index].Generation == handle.generation;
        }
        inline size_t Size() const noexcept
        {
            std::shared_lock<std::shared_mutex> lock(_mutex);
            return slots.size() - freeIndices.size();
        }

    private:
        eastl::vector<Slot> slots;
        eastl::vector<uint32_t> freeIndices;
        mutable std::shared_mutex _mutex;
    };

    template<typename Item>
    inline constexpr const typename ThreadSafeSlotMap<Item>::Handle ThreadSafeSlotMap<Item>::Handle::Invalid;
}
