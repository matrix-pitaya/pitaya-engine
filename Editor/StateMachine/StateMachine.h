#pragma once

#include<Editor/Common/PlayMode.h>
#include<Engine/Common/PlayModeRequest.h>

#include<utility>

namespace Pitaya::Editor
{
	class Editor;
	class StateMachine
	{
		friend class Editor;
	private:
		StateMachine() = default;
		~StateMachine() = default;

	public:
		StateMachine(const StateMachine&) = delete;
		StateMachine& operator=(const StateMachine&) = delete;
		StateMachine(StateMachine&&) = delete;
		StateMachine& operator=(StateMachine&&) = delete;

	public:
		inline PlayMode GetPlayMode() const noexcept
		{
			return playMode;
		}
		inline void RequestPlayMode(Pitaya::Engine::PlayModeRequest request) noexcept
		{
			pendingRequest = request;
		}
		inline Pitaya::Engine::PlayModeRequest TakePlayModeRequest() noexcept
		{
			return std::exchange(pendingRequest, Pitaya::Engine::PlayModeRequest::None);
		}
		inline void CompletePlayModeRequest(Pitaya::Engine::PlayModeRequest request, bool success) noexcept
		{
			if (!success)
				return;

			switch (request)
			{
				case Pitaya::Engine::PlayModeRequest::Play:
				case Pitaya::Engine::PlayModeRequest::Resume:
					playMode = PlayMode::Play;
					break;

				case Pitaya::Engine::PlayModeRequest::Pause:
					playMode = PlayMode::Paused;
					break;

				case Pitaya::Engine::PlayModeRequest::Stop:
					playMode = PlayMode::Edit;
					break;

				case Pitaya::Engine::PlayModeRequest::None:
					break;
			}
		}

	private:
		Pitaya::Editor::PlayMode playMode = Pitaya::Editor::PlayMode::Edit;
		Pitaya::Engine::PlayModeRequest pendingRequest = Pitaya::Engine::PlayModeRequest::None;
	};
}
