#pragma once

#include<eastl/unordered_set.h>
#include<eastl/vector.h>
#include<functional>
#include<stdexcept>
#include<utility>
#include<Core/Allocate/Allocate.h>

namespace Pitaya::Core
{
    template<typename T>
    class ObjectPool
    {
    public:
        ObjectPool(std::function<void(T*)> OnGet = nullptr, std::function<void(T*)> OnRelease = nullptr, size_t count = 0)
            : OnGet(std::move(OnGet)), OnRelease(std::move(OnRelease))
        {
            idleObjects.reserve(count);
            for (size_t i = 0; i < count; ++i)
            {
                void* mem = Pitaya::Core::AllocateAligned(sizeof(T), alignof(T));
                idleObjects.emplace_back(new (mem) T());
            }
        }
        ~ObjectPool()
        {
            for (T* object : activeObjects)
            {
                if (OnRelease) { OnRelease(object); }
                object->~T();
                Pitaya::Core::FreeAligned(object, alignof(T));
            }
            activeObjects.clear();

            for (T* object : idleObjects)
            {
                if (OnRelease) { OnRelease(object); }
                object->~T();
                Pitaya::Core::FreeAligned(object, alignof(T));
            }
            idleObjects.clear();
        }

    public:
        ObjectPool(const ObjectPool&) = delete;
        ObjectPool& operator=(const ObjectPool&) = delete;
        ObjectPool(ObjectPool&&) = delete;
        ObjectPool& operator=(ObjectPool&&) = delete;

    public:
        inline T* Get()
        {
            T* object = nullptr;
            if (idleObjects.empty())
            {
                void* mem = Pitaya::Core::AllocateAligned(sizeof(T), alignof(T));
                object = new (mem) T();
            }
            else
            {
                object = idleObjects.back();
                idleObjects.pop_back();
            }

            if (OnGet) { OnGet(object); }
            activeObjects.insert(object);
            return object;
        }
        inline void Release(T* object)
        {
            if (!object) { return; }

            auto iterator = activeObjects.find(object);
            if (iterator == activeObjects.end())
            {
                throw std::runtime_error("ObjectPool::Release: Object not managed by this pool!");
            }

            if (OnRelease) { OnRelease(object); }
            activeObjects.erase(iterator);
            idleObjects.push_back(object);
        }

    private:
        std::function<void(T*)> OnGet;
        std::function<void(T*)> OnRelease;
        eastl::vector<T*> idleObjects;
        eastl::unordered_set<T*> activeObjects;
    };
}
