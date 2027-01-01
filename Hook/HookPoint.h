#pragma once

#include<Hook/Hook.h>
#include<Engine/Common/GameplayRequest.h>
#include<Core/PassKey/PassKey.h>
#include<Core/Container/SlotMap.h>
#include<Log/Common/LogLevel.h>
#include<Engine/API/def.h>
#include<eastl/string_view.h>

namespace Pitaya::Engine { class Engine; }
namespace Pitaya::Render { class Renderer; class RenderPipeline; }
namespace Pitaya::Graphic { struct FrameBuffer; }

namespace Pitaya::Engine
{
	//Lifecycle
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PreBeginFrame_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PreFixedUpdate_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PreUpdate_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PreLateUpdate_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PreEndFrame_Hook;

	//Renderer
	extern "C" ENGINE_API extern Hook<bool(ENGINE_CALL)(void*) noexcept> Global_PreRendererStartup_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)() noexcept> Global_PostRendererShutdown_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PostRenderPacketParseCommand_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PostRenderPacketSwapBuffer_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PostRendererBeginRenderFrame_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PreRendererEndRenderFrame_Hook;
	extern "C" ENGINE_API extern Hook<bool(ENGINE_CALL)(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle) noexcept> Global_PostRenderContextInitialized_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)() noexcept> Global_PreRenderContextRelease_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, Pitaya::Render::RenderPipeline*)> Global_PreRenderPipelineExecute_Hook;
	extern "C" ENGINE_API extern Hook<bool(ENGINE_CALL)()> Global_HasAdditionalDrawData_Hook;
	extern "C" ENGINE_API extern Hook<bool(ENGINE_CALL)()> Global_ShouldSubmitSceneCameraPass_Hook;
	extern "C" ENGINE_API extern Hook<bool(ENGINE_CALL)()> Global_ShouldSkipFinalBlit_Hook;

	//Gameplay
	extern "C" ENGINE_API extern Hook<GameplayRequest(ENGINE_CALL)()> Global_TakeGameplayRequest_Hook;
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)(GameplayRequest, bool)> Global_CompleteGameplayRequest_Hook;
	extern "C" ENGINE_API extern Hook<bool(ENGINE_CALL)()> Global_ShouldRunGameplay_Hook;

	//FileSystem
	extern "C" ENGINE_API extern Hook<bool(ENGINE_CALL)()> Global_ShouldWatchFiles_Hook;

	//Time
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)()> Global_PostChronometerTick_Hook;
	
	//Log
	extern "C" ENGINE_API extern Hook<void(ENGINE_CALL)(Pitaya::Log::LogLevel, eastl::string_view)> Global_PostLog_Hook;
}
