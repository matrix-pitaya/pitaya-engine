#include<Hook/HookPoint.h>

//Lifecycle
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PreBeginFrame_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PreFixedUpdate_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PreUpdate_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PreLateUpdate_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PreEndFrame_Hook;
			    
//Renderer
Pitaya::Engine::Hook<bool(ENGINE_CALL)(void*) noexcept> Pitaya::Engine::Global_PreRendererStartup_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)() noexcept> Pitaya::Engine::Global_PostRendererShutdown_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook;
Pitaya::Engine::Hook<bool(ENGINE_CALL)(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle) noexcept> Pitaya::Engine::Global_PostRenderContextInitialized_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)() noexcept> Pitaya::Engine::Global_PreRenderContextRelease_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, Pitaya::Render::RenderPipeline*)> Pitaya::Engine::Global_PreRenderPipelineExecute_Hook;
Pitaya::Engine::Hook<bool(ENGINE_CALL)()> Pitaya::Engine::Global_HasAdditionalDrawData_Hook;
Pitaya::Engine::Hook<bool(ENGINE_CALL)()> Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook;
Pitaya::Engine::Hook<bool(ENGINE_CALL)()> Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook;

//Gameplay
Pitaya::Engine::Hook<Pitaya::Engine::GameplayRequest(ENGINE_CALL)()> Pitaya::Engine::Global_TakeGameplayRequest_Hook;
Pitaya::Engine::Hook<void(ENGINE_CALL)(Pitaya::Engine::GameplayRequest, bool)> Pitaya::Engine::Global_CompleteGameplayRequest_Hook;
Pitaya::Engine::Hook<bool(ENGINE_CALL)()> Pitaya::Engine::Global_ShouldRunGameplay_Hook;

//FileSystem
Pitaya::Engine::Hook<bool(ENGINE_CALL)()> Pitaya::Engine::Global_ShouldWatchFiles_Hook;

//Time
Pitaya::Engine::Hook<void(ENGINE_CALL)()> Pitaya::Engine::Global_PostChronometerTick_Hook;

//Log
Pitaya::Engine::Hook<void(ENGINE_CALL)(Pitaya::Log::LogLevel, eastl::string_view)> Pitaya::Engine::Global_PostLog_Hook;
