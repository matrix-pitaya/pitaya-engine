#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/RefCount/AtomicRefCount.h>

#include<atomic>
#include<cstdint>
#include<functional>
#include<utility>

namespace Pitaya::Asset
{
    class AssetHub;

    enum class RequestState : uint8_t
    {
        Pending,
        Completed,
        Failed,
        Cancelled,

        Invalid
    };

    class AssetRequest final
    {
        friend class Pitaya::Asset::AssetHub;
    private:
        struct Request
        {
            explicit Request(std::function<void(RequestState)> callback) noexcept
                : Callback(std::move(callback))
            {
                RefCount.AddRefCount();
            }

            Pitaya::Core::AtomicRefCount RefCount;
            std::atomic<RequestState> State{ RequestState::Pending };
            std::function<void(RequestState)> Callback;
        };

    public:
        explicit AssetRequest(std::function<void(RequestState)> callback = {})
            : request(Pitaya::Core::New<Request>(std::move(callback))) {}
        ~AssetRequest() noexcept
        {
            if (request && request->RefCount.ReduceRefCount())
            {
                std::atomic_thread_fence(std::memory_order_acquire);
                Pitaya::Core::Delete(request);
            }
        }
        AssetRequest(const AssetRequest& other) noexcept
            : request(other.request)
        {
            if (request) { request->RefCount.AddRefCount(); }
        }
        AssetRequest(AssetRequest&& other) noexcept
            : request(std::exchange(other.request, nullptr)) {}
        AssetRequest& operator=(AssetRequest other) noexcept
        {
            std::swap(request, other.request);
            return *this;
        }

    public:
        inline RequestState GetState() const noexcept
        {
            return request ? request->State.load(std::memory_order_acquire) : RequestState::Invalid;
        }
        inline void Cancel() noexcept
        {
            if (!request) { return; }
            auto expected = RequestState::Pending;
            request->State.compare_exchange_strong(expected, RequestState::Cancelled);
        }

    private:
        // AssetHub delivers completions on the main thread, including cancellations.
        inline void Settle(RequestState state)
        {
            if (!request || state == RequestState::Invalid) { return; }
            auto expected = RequestState::Pending;
            if (!request->State.compare_exchange_strong(expected, state))
                state = expected;

            if (state == RequestState::Pending || !request->Callback) { return; }

            // Detach before invocation so a callback can release or re-enter this request.
            std::function<void(RequestState)> callback;
            callback.swap(request->Callback);
            callback(state);
        }
        inline void Abandon() noexcept
        {
            Cancel();
            if (request) { request->Callback = nullptr; }
        }

    private:
        Request* request;
    };
}
