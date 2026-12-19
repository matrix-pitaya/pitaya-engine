#pragma once

#include<Engine/Common/GameplayRequest.h>

#include<cstdint>
#include<utility>

namespace Pitaya::Editor
{
	class Editor;
	class StateMachine
	{
		friend class Editor;
	private:
		enum class State : uint8_t
		{
			Editing,
			Playing,
			Paused,
		};

	private:
		StateMachine() = default;
		~StateMachine() = default;

	public:
		StateMachine(const StateMachine&) = delete;
		StateMachine& operator=(const StateMachine&) = delete;
		StateMachine(StateMachine&&) = delete;
		StateMachine& operator=(StateMachine&&) = delete;

	public:
		inline bool IsGameplayActive() const noexcept
		{
			return state != State::Editing;
		}
		inline bool IsPaused() const noexcept
		{
			return state == State::Paused;
		}
		inline bool ShouldRunGameplay() const noexcept
		{
			return state == State::Playing;
		}

	public:
		inline Pitaya::Engine::GameplayRequest TakeGameplayRequest() noexcept
		{
			return std::exchange(pendingRequest, Pitaya::Engine::GameplayRequest::None);
		}
		inline void RequestGameplay(Pitaya::Engine::GameplayRequest request) noexcept
		{
			pendingRequest = request;
		}
		inline void CompleteGameplayRequest(Pitaya::Engine::GameplayRequest request, bool success) noexcept
		{
			if (!success)
				return;

			switch (request)
			{
				case Pitaya::Engine::GameplayRequest::Play:
				case Pitaya::Engine::GameplayRequest::Resume:
					state = State::Playing;
					break;

				case Pitaya::Engine::GameplayRequest::Pause:
					state = State::Paused;
					break;

				case Pitaya::Engine::GameplayRequest::Stop:
					state = State::Editing;
					break;

				case Pitaya::Engine::GameplayRequest::None:
					break;
			}
		}

	private:
		Pitaya::Editor::StateMachine::State state = State::Editing;
		Pitaya::Engine::GameplayRequest pendingRequest = Pitaya::Engine::GameplayRequest::None;
	};
}
