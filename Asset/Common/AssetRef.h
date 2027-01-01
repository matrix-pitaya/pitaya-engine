#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/Identifier/GUID.h>
#include<Asset/Common/AssetState.h>

#include<atomic>
#include<stdexcept>
#include<utility>

namespace Pitaya::Asset
{
    // Asset data is published on the main thread. Copies of a reference may be
    // released on other threads even after the cache has detached the entry.
    class AssetRefCount
    {
    public:
        inline uint32_t GetRefCount() const noexcept
        {
            return count.load(std::memory_order_acquire) & ~CacheOwner;
        }
        inline bool HasRef() const noexcept
        {
            return GetRefCount() != 0;
        }
        inline void AddRefCount() noexcept
        {
            count.fetch_add(1, std::memory_order_relaxed);
        }
        inline bool ReduceRefCount() noexcept
        {
            return count.fetch_sub(1, std::memory_order_acq_rel) == 1;
        }
        inline bool Detach() noexcept
        {
            return count.fetch_and(~CacheOwner, std::memory_order_acq_rel) == CacheOwner;
        }

    private:
        // The cache owns the high bit. Only the final owner frees the entry.
        inline static constexpr uint32_t CacheOwner = 1u << 31;

    private:
        std::atomic<uint32_t> count{ CacheOwner };
    };

    template<typename T>
    struct AssetEntry final
    {
        T* Data = nullptr;
        T* Pending = nullptr;
        Pitaya::Core::GUID GUID;
        AssetRefCount RefCount;
        AssetStatus State = AssetStatus::Unloaded;
        RenderResourceState RenderState = RenderResourceState::Uninitialized;
        uint64_t Revision = 0;
        uint64_t UnusedSince = 0;
        bool BuiltIn = false;

        inline void Publish() noexcept
        {
            if (!Pending) { return; }
            auto* previous = std::exchange(Data, std::exchange(Pending, nullptr));
            State = AssetStatus::Loaded;
            if (RenderState == RenderResourceState::Pending)
                RenderState = RenderResourceState::Resident;
            Pitaya::Core::Delete(previous);
        }
        inline void Fail() noexcept
        {
            Pitaya::Core::Delete(std::exchange(Pending, nullptr));
            State = AssetStatus::Failed;
            if (RenderState == RenderResourceState::Pending)
                RenderState = Data ? RenderResourceState::Resident : RenderResourceState::Failed;
        }
        inline void Detach() noexcept
        {
            State = AssetStatus::Unloaded;
            RenderState = RenderResourceState::Uninitialized;
            Pitaya::Core::Delete(std::exchange(Pending, nullptr));
            Pitaya::Core::Delete(std::exchange(Data, nullptr));
            if (RefCount.Detach()) { Pitaya::Core::Delete(this); }
        }
    };

    template<typename T>
    class AssetRef
    {
    public:
        AssetRef() noexcept = default;
        ~AssetRef() noexcept
        {
            if (entry && entry->RefCount.ReduceRefCount()) { Pitaya::Core::Delete(entry); }
        }
        AssetRef(std::nullptr_t) noexcept
            : entry(nullptr) {}
        explicit AssetRef(AssetEntry<T>* entry) noexcept
            : entry(entry)
        {
            if (entry) { entry->RefCount.AddRefCount(); }
        }
        AssetRef(const AssetRef& other) noexcept
            : entry(other.entry)
        {
            if (entry) { entry->RefCount.AddRefCount(); }
        }
        AssetRef(AssetRef&& other) noexcept
            : entry(std::exchange(other.entry, nullptr)) {}
        AssetRef& operator=(AssetRef other) noexcept
        {
            std::swap(entry, other.entry);
            return *this;
        }
        AssetRef& operator=(std::nullptr_t) noexcept
        {
            return *this = AssetRef();
        }
        AssetRef& operator=(AssetEntry<T>* entry) noexcept
        {
            return *this = AssetRef(entry);
        }

    public:
        explicit operator bool() const noexcept
        {
            return entry != nullptr;
        }
        bool operator==(std::nullptr_t) const noexcept
        {
            return entry == nullptr;
        }
        bool operator!=(std::nullptr_t) const noexcept
        {
            return entry != nullptr;
        }
        bool operator==(const AssetRef& other) const noexcept
        {
            return entry == other.entry;
        }
        bool operator!=(const AssetRef& other) const noexcept
        {
            return entry != other.entry;
        }

    public:
        T& operator*() const
        {
            if (auto* data = Get()) { return *data; }
            throw std::runtime_error("Asset is not available.");
        }
        T* operator->() const noexcept
        {
            return Get();
        }

    public:
        inline AssetStatus GetState() const noexcept
        {
            return entry ? entry->State : AssetStatus::Unloaded;
        }
        inline uint64_t GetRevision() const noexcept
        {
            return entry ? entry->Revision : 0;
        }
        inline bool IsReady() const noexcept
        {
            return Get() != nullptr;
        }
        inline T* Get() const noexcept
        {
            return entry ? entry->Data : nullptr;
        }
        inline T* GetNativeAssetData() const noexcept
        {
            return Get();
        }
        inline void Reset() noexcept
        {
            *this = nullptr;
        }
        inline Pitaya::Core::GUID GetGUID() const noexcept
        {
            return entry ? entry->GUID : Pitaya::Core::GUID();
        }

    private:
        AssetEntry<T>* entry = nullptr;
    };
}
