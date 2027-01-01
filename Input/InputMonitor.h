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
			static bool Initialize(InputMonitor*)
			{
				return true;
			}
			static void Release(InputMonitor*)
			{

			}
			static bool Startup(InputMonitor* inputMonitor)
			{
				return inputMonitor->Startup();
			}
			static void Shutdown(InputMonitor* inputMonitor)
			{
				inputMonitor->Shutdown();
			}
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<InputMonitor>;
		private:
			static void OnCreateCompleted(InputMonitor*) noexcept
			{

			}
			static void OnCreateFailed(InputMonitor*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnDestroyFailed() noexcept
			{

			}
			static void OnInitializeCompleted(InputMonitor*) noexcept
			{

			}
			static void OnInitializeFailed(InputMonitor*) noexcept
			{

			}
			static void OnReleaseCompleted(InputMonitor*) noexcept
			{

			}
			static void OnReleaseFailed(InputMonitor*) noexcept
			{

			}
			static void OnStartupCompleted(InputMonitor*) noexcept
			{

			}
			static void OnStartupFailed(InputMonitor*) noexcept
			{

			}
			static void OnShutdownCompleted(InputMonitor*) noexcept
			{

			}
			static void OnShutdownFailed(InputMonitor*) noexcept
			{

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
		bool Startup();
		void Shutdown();

	public:
		inline void UpdateSnapshots(Pitaya::Core::PassKey<Pitaya::Engine::Engine>) noexcept
		{
			for (size_t i = 0; i < keyStates.size(); ++i)
				keyStates[i] = static_cast<uint8_t>(((keyStates[i] & 1u) << 1) + hardwareState[i]);
		}

	public:
		inline bool GetKeyDown(Pitaya::Input::KeyCode keyCode) const noexcept
		{
			const auto index = static_cast<size_t>(keyCode);
			return index < keyStates.size() && (keyStates[index] & 1u) != 0;
		}
		inline bool GetKeyPressed(Pitaya::Input::KeyCode keyCode) const noexcept
		{
			const auto index = static_cast<size_t>(keyCode);
			return index < keyStates.size() && keyStates[index] == 1;
		}
		inline bool GetKeyReleased(Pitaya::Input::KeyCode keyCode) const noexcept
		{
			const auto index = static_cast<size_t>(keyCode);
			return index < keyStates.size() && keyStates[index] == 2;
		}
		inline const std::array<uint8_t, KeyCodeCount>& GetKeyStates() const noexcept
		{
			return keyStates;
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
		// Bit 1 is the previous frame, bit 0 is the current frame.
		// 00: up, 01: just pressed, 10: just released, 11: held.
		std::array<uint8_t, Pitaya::Input::KeyCodeCount> keyStates = {};
		std::array<bool, Pitaya::Input::KeyCodeCount> hardwareState = {};

		Pitaya::Event::EventToken keyToken;
		Pitaya::Event::EventToken mouseButtonToken;
	};
}
