#pragma once

#include<Core/Allocate/Allocate.h>
#include<Context/Common/Module.h>
#include<Event/Common/Event.h>
#include<Event/Common/EventToken.h>
#include<Event/Common/EventCallBack.h>
#include<Event/Common/FuncTable.h>

#include<array>
#include<utility>
#include<functional>

namespace Pitaya::Event
{
	class EventDispatcher
	{
	public:
		struct Factory
		{
			friend class Pitaya::Engine::Module<EventDispatcher>;
		private:
			static EventDispatcher* Create()
			{
				return PITAYA_NEW(EventDispatcher);
			}
			static void Destroy(EventDispatcher* eventDispatcher)
			{
				PITAYA_DELETE(eventDispatcher);
			}
			static bool Initialize(EventDispatcher* eventDispatcher)
			{
				return eventDispatcher->Initialize();
			}
			static void Release(EventDispatcher* eventDispatcher)
			{
				eventDispatcher->Release();
			}
			static bool Startup(EventDispatcher*)
			{
				return true;
			}
			static void Shutdown(EventDispatcher*)
			{

			}
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<EventDispatcher>;
		private:
			static void OnCreateCompleted(EventDispatcher*) noexcept
			{

			}
			static void OnCreateFailed(EventDispatcher*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnDestroyFailed() noexcept
			{

			}
			static void OnInitializeCompleted(EventDispatcher*) noexcept
			{

			}
			static void OnInitializeFailed(EventDispatcher*) noexcept
			{

			}
			static void OnReleaseCompleted(EventDispatcher*) noexcept
			{

			}
			static void OnReleaseFailed(EventDispatcher*) noexcept
			{

			}
			static void OnStartupCompleted(EventDispatcher*) noexcept
			{

			}
			static void OnStartupFailed(EventDispatcher*) noexcept
			{

			}
			static void OnShutdownCompleted(EventDispatcher*) noexcept
			{

			}
			static void OnShutdownFailed(EventDispatcher*) noexcept
			{

			}
		};

	private:
		struct EventRegistry
		{
		public:
			inline void Clear() noexcept
			{
				for (auto& map : maps)
				{
					map.Clear();
				}
			}
			inline auto Emplace(EventType type, EventCallBack callback) noexcept
			{
				return maps[static_cast<uint32_t>(type)].Emplace(std::move(callback));
			}
			inline bool Contains(EventType type, Pitaya::Core::SlotMap<EventCallBack>::Handle handle) const noexcept
			{
				return maps[static_cast<uint32_t>(type)].Get(handle) != nullptr;
			}
			inline bool Erase(EventType type, Pitaya::Core::SlotMap<EventCallBack>::Handle handle) noexcept
			{
				return maps[static_cast<uint32_t>(type)].Remove(handle);
			}
			inline auto Each(EventType type) noexcept
			{
				return maps[static_cast<uint32_t>(type)].Each();
			}

		private:
			std::array<Pitaya::Core::SlotMap<EventCallBack>, EventTypeCount> maps = {};
		};

	private:
		EventDispatcher() = default;
		~EventDispatcher() = default;

	public:
		EventDispatcher(const EventDispatcher&) = delete;
		EventDispatcher& operator=(const EventDispatcher&) = delete;
		EventDispatcher(EventDispatcher&&) = delete;
		EventDispatcher& operator=(EventDispatcher&&) = delete;

	private:
		bool Initialize();
		void Release();

	public:
		EventToken Subscribe(EventType type, void (*OnCallBack)(void*, Event), void* listener) noexcept;
		bool UnSubscribe(EventToken eventToken) noexcept;
		void Emit(Event event) noexcept;

	private:
		EventRegistry registry;
	};
}
