#pragma once

#include<queue>
#include<mutex>
#include<utility>

namespace Pitaya::Core
{
	template <typename T>
	class ThreadSafeQueue
	{
	public:
		ThreadSafeQueue() = default;
		~ThreadSafeQueue() = default;
		ThreadSafeQueue(const ThreadSafeQueue&) = delete;
		ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;
		ThreadSafeQueue(ThreadSafeQueue&&) = delete;
		ThreadSafeQueue& operator=(ThreadSafeQueue&&) = delete;

	public:
        inline bool Empty() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return queue.empty();
        }
        inline void Push(const T& item)
        {
            std::lock_guard<std::mutex> lock(mutex);
            queue.push(item);
        }
        inline void Push(T&& item)
        {
            std::lock_guard<std::mutex> lock(mutex);
            queue.push(std::move(item));
        }
        inline bool Pop(T& outItem)
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (queue.empty())
            {
                return false;
            }

            outItem = std::move(queue.front());
            queue.pop();
            return true;
        }
        inline std::queue<T> PopAll()
        {
            std::queue<T> out;
            PopAll(out);
            return out;
        }
        // The caller must provide an empty destination for the swap.
        inline void PopAll(std::queue<T>& out)
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (!queue.empty())
                out.swap(queue);
        }
        inline std::queue<T> PopN(size_t n)
        {
            std::queue<T> out;
            PopN(n, out);
            return out;
        }
        // Append up to n entries to a caller-owned queue.
        inline void PopN(size_t n, std::queue<T>& out)
        {
            std::lock_guard<std::mutex> lock(mutex);
            for (size_t i = 0; i < n && !queue.empty(); ++i)
            {
                out.push(std::move(queue.front()));
                queue.pop();
            }
        }

	private:
		mutable std::mutex mutex;
		std::queue<T> queue;
	};
}
