#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>
#include<Context/Common/Module.h>

#include<Input/Common/KeyCode.h>
#include<Event/Common/Event.h>
#include<array>

namespace Pitaya::Input
{
	class InputMonitor
	{
	public:
		struct Factory
		{
			friend class Pitaya::Engine::Module<InputMonitor>;
		private:
			static InputMonitor* Create()
			{
				return PITAYA_NEW(InputMonitor);
			}
			static void Destroy(InputMonitor* inputMonitor)
			{
				PITAYA_DELETE(inputMonitor);
			}
		};
		struct Lifecycle
		{
			friend class Pitaya::Engine::Module<InputMonitor>;
		private:
			static bool Initialize(InputMonitor* inputMonitor)
			{
				return inputMonitor->Initialize();
			}
			static void Release(InputMonitor* inputMonitor)
			{
				inputMonitor->Release();
			}
		};

	private:
		InputMonitor() = default;
		~InputMonitor() = default;

	public:
		InputMonitor(const InputMonitor&) = delete;
		InputMonitor& operator=(const InputMonitor&) = delete;
		InputMonitor(InputMonitor&&) = delete;
		InputMonitor& operator=(InputMonitor&&) = delete;

	private:
		bool Initialize();
		void Release();

	public:
		inline void PrepareNewFrame(Pitaya::Core::PassKey<Pitaya::Engine::Engine>) noexcept
		{
			previousFrameState = currentFrameState;
		}
		inline void UpdateSnapshots(Pitaya::Core::PassKey<Pitaya::Engine::Engine>) noexcept
		{
			currentFrameState = hardwareState;
		}

	public:
		inline bool GetKeyDown(Pitaya::Input::KeyCode keyCode) const noexcept
		{ 
			const auto index = static_cast<size_t>(keyCode);
			return index < currentFrameState.size() && currentFrameState[index];
		}
		inline bool GetKeyPressed(Pitaya::Input::KeyCode keyCode) const noexcept
		{
			const auto index = static_cast<size_t>(keyCode);
			return index < currentFrameState.size() && currentFrameState[index] && !previousFrameState[index];
		}
		inline bool GetKeyReleased(Pitaya::Input::KeyCode keyCode) const noexcept
		{
			const auto index = static_cast<size_t>(keyCode);
			return index < currentFrameState.size() && !currentFrameState[index] && previousFrameState[index];
		}

	private:
		inline void OnKey(Pitaya::Event::Event event)
		{
			const auto index = static_cast<size_t>(event.args.key.code);
			if (index < hardwareState.size())
			{
				hardwareState[index] = (event.args.key.action != 0);
			}
		}
		inline void OnMouseButton(Pitaya::Event::Event event)
		{
			const auto index = static_cast<size_t>(event.args.mouseButton.button);
			if (index < hardwareState.size())
			{
				hardwareState[index] = (event.args.mouseButton.action != 0);
			}
		}

	private:
		inline static void OnKey(void* listener, Pitaya::Event::Event event)
		{
			static_cast<Pitaya::Input::InputMonitor*>(listener)->OnKey(event);
		}
		inline static void OnMouseButton(void* listener, Pitaya::Event::Event event)
		{
			static_cast<Pitaya::Input::InputMonitor*>(listener)->OnMouseButton(event);
		}

	private:
		std::array<bool, Pitaya::Input::KeyCodeCount> currentFrameState = {};
		std::array<bool, Pitaya::Input::KeyCodeCount> previousFrameState = {};
		std::array<bool, Pitaya::Input::KeyCodeCount> hardwareState = {};

		Pitaya::Event::EventToken keyToken;
		Pitaya::Event::EventToken mouseButtonToken;
	};
}
