#include<Editor/Editor.h>
#include<Event/Common/FuncTable.h>
#include<Render/RenderPipeline.h>
#include<Physics/Frontend/PhysicsSimulator.h>
#include<Time/Common/FuncTable.h> 
#include<Core/Utils/System.h>
#include<Core/Utils/Check.h>
#include<Hook/def.h>

extern "C" EDITOR_API void EDITOR_CALL AttachRuntimeEnv(int argc, char** argv)
{
	Pitaya::Editor::Editor::AttachRuntimeEnv(argc,argv);
}

bool Pitaya::Editor::Editor::Initialize_Main(void* nativeWindow)
{
	mouseScrollToken = Pitaya::Event::Subscribe(
		Pitaya::Event::EventType::MouseScroll,
		&Pitaya::Editor::Editor::OnMouseScroll, this);
	
	mouseCurrsorMoveToken = Pitaya::Event::Subscribe(
		Pitaya::Event::EventType::MouseCurrsorMove,
		&Pitaya::Editor::Editor::OnMouseCurrsorMove, this);
	
	return camera.Initialize_Main() && gui.Initialize_Main(nativeWindow);
}
bool Pitaya::Editor::Editor::Initialize_Render(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle rtHandle)
{
	return camera.Initialize_Render() && gui.Initialize_Render(rtHandle, camera.renderTarget.FinalFrameBufferHandle);
}
void Pitaya::Editor::Editor::Release_Main()
{
	Pitaya::Event::UnSubscribe(mouseScrollToken);
	Pitaya::Event::UnSubscribe(mouseCurrsorMoveToken);
	scriptCompiler.Release();
	camera.Release_Main();
	gui.Release_Main();
}
void Pitaya::Editor::Editor::Release_Render()
{
	camera.Release_Render();
	gui.Release_Render();
}
void Pitaya::Editor::Editor::BeginFrame()
{
	profiler.BeginFrame();
}
void Pitaya::Editor::Editor::FixedUpdate()
{

}
void Pitaya::Editor::Editor::Updata()
{
	camera.Update();
}
void Pitaya::Editor::Editor::LateUpdate()
{

}
void Pitaya::Editor::Editor::EndFrame()
{
	if (!stateMachine.IsGameplayActive())
		scriptCompiler.Update(&scriptRegistry);

	profiler.EndFrame();
}
void Pitaya::Editor::Editor::OnMouseScroll(Pitaya::Event::Event event)
{
	if (gui.panels.sceneViewportPanel.GetIsFocused())
	{
		camera.OnMouseScroll(event.args.mouseScroll);
	}
}
void Pitaya::Editor::Editor::OnMouseCurrsorMove(Pitaya::Event::Event event)
{
	if (gui.panels.sceneViewportPanel.GetIsFocused())
	{
		camera.OnMouseCurrsorMove(event.args.mouseCurrsor);
	}
}
void Pitaya::Editor::Editor::AttachRuntimeEnv(int argc, char** argv)
{
	struct HookFunc
	{
		static void PreBeginFrame()
		{
			Pitaya::Editor::Editor::Instance().BeginFrame();
		}
		static void PreFixedUpdate()
		{
			Pitaya::Editor::Editor::Instance().FixedUpdate();
		}
		static void PreUpdate()
		{
			Pitaya::Editor::Editor::Instance().Updata();
		}
		static void PreLateUpdate()
		{
			Pitaya::Editor::Editor::Instance().LateUpdate();
		}
		static void PreEndFrame()
		{
			Pitaya::Editor::Editor::Instance().EndFrame();
		}
		static void PostRendererIntialize(void* nativeWindow)
		{
			if (!Pitaya::Editor::Editor::Instance().Initialize_Main(nativeWindow))
				throw std::runtime_error("Editor Main Initialzie Fail!");
		}
		static void PostRendererRelease()
		{
			Pitaya::Editor::Editor::Instance().Release_Main();
		}
		static void PostRenderContextInitialized(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle rtHandle)
		{
			PITAYA_CHECK(Pitaya::Editor::Editor::Instance().Initialize_Render(rtHandle))
		}
		static void PreRenderContextReleased()
		{
			Pitaya::Editor::Editor::Instance().Release_Render();
		}
		static void PostRendererSwapBuffer()
		{
			Pitaya::Editor::Editor::Instance().gui.drawer.SwapBuffer(Pitaya::Core::PassKey<Pitaya::Editor::Editor>());
		}
		static void PreRendererEndRenderFrame()
		{
			Pitaya::Editor::Editor::Instance().gui.drawer.CreateFrontDrawData(Pitaya::Core::PassKey<Pitaya::Editor::Editor>());
		}
		static void PostRendererBeginRenderFrame()
		{
			Pitaya::Editor::Editor::Instance().gui.drawer.ReleaseFrontDrawData(Pitaya::Core::PassKey<Pitaya::Editor::Editor>());
		}
		static bool ShouldWakeupRenderThread()
		{
			return Pitaya::Editor::Editor::Instance().gui.drawer.HasRenderDrawData(Pitaya::Core::PassKey<Pitaya::Editor::Editor>());
		}
		static bool ShouldSubmitSceneCameraPass()
		{
			return Pitaya::Editor::Editor::Instance().gui.panels.gameViewportPanel.GetIsVisable();
		}
		static void PreRenderPipelineExecute(Pitaya::Core::PassKey<Pitaya::Engine::Engine> passkey, Pitaya::Render::RenderPipeline* renderPipeline)
		{
			auto& editor = Pitaya::Editor::Editor::Instance();

			//提交EditorCamera
			if (editor.gui.panels.sceneViewportPanel.GetIsVisable())
			{
				//TODO 增加特殊网格对象
				if (editor.gui.context.GizmoState.ShowGrid)
				{
					//renderPipeline->AddRenderObject();
				}

				renderPipeline->AddRenderPass(passkey,
					editor.camera.GetCameraSnapshot(), editor.camera.GetPostProcessSettings(),
					editor.camera.GetCullingMask(), editor.camera.GetNativeRenderTarget(),
					editor.camera.GetCameraState().NearClip, editor.camera.GetCameraState().FarClip);
			}

			//提交UI
			editor.gui.NewFrame();
		}
		static void PostRendererParseCommand()
		{
			auto& editor = Pitaya::Editor::Editor::Instance();
			editor.gui.drawer.Draw(Pitaya::Core::PassKey<Pitaya::Editor::Editor>());
			editor.gui.drawer.ReleaseBackDrawData(Pitaya::Core::PassKey<Pitaya::Editor::Editor>());
		}
		static void PostChronometerTick()
		{
			auto& editor = Pitaya::Editor::Editor::Instance();
			if (editor.gui.panels.profilerPanel.GetIsVisable())
			{
				editor.profiler.SetTimeState({ Pitaya::Time::delta(), Pitaya::Physics::PhysicsSimulator::FixedTimestep, Pitaya::Time::UnscaledDelta(),
					Pitaya::Time::TimeScale(), Pitaya::Time::Framerate(), Pitaya::Time::Seconds(), Pitaya::Time::Milliseconds() });
			}
		}
		static void PostLog(Pitaya::Log::LogLevel level, eastl::string_view message)
		{
			Pitaya::Editor::Editor::Instance().gui.panels.consolePanel.Console(level, message);
		}
		static Pitaya::Engine::GameplayRequest TakeGameplayRequest() noexcept
		{
			auto& editor = Pitaya::Editor::Editor::Instance();
			if (editor.scriptCompiler.IsBusy() && !editor.stateMachine.IsGameplayActive())
				return Pitaya::Engine::GameplayRequest::None;

			return editor.stateMachine.TakeGameplayRequest();
		}
		static void CompleteGameplayRequest(Pitaya::Engine::GameplayRequest request, bool success) noexcept
		{
			Pitaya::Editor::Editor::Instance().stateMachine.CompleteGameplayRequest(request, success);
		}
		static bool ShouldRunGameplay() noexcept
		{
			return Pitaya::Editor::Editor::Instance().stateMachine.ShouldRunGameplay();
		}
		static bool TerminateRenderPipelineSubmitFinalBlit()
		{
			return true;	//只要有Editor.dll挂载 就应该将MainDisplayRT渲染到Imgui 再由Imgui渲染到0号缓冲区
		}
	};

	MOUNT_PREBEGINFRAME_HOOK(HookFunc::PreBeginFrame, "Editor::BeginFrame")
	MOUNT_PREFIXEDUPDATE_HOOK(HookFunc::PreFixedUpdate, "Editor::FixUpdate")
	MOUNT_PREUPDATE_HOOK(HookFunc::PreUpdate, "Editor::Update")
	MOUNT_PRELATEUPDATE_HOOK(HookFunc::PreLateUpdate, "Editor::LateUpdate")
	MOUNT_PREENDFRAME_HOOK(HookFunc::PreEndFrame, "Editor::EndFrame")
	MOUNT_POSTRENDERERINTIALIZE_HOOK(HookFunc::PostRendererIntialize, "Editor::Initialize")
	MOUNT_POSTRENDERERRELEASE_HOOK(HookFunc::PostRendererRelease, "Editor::Release")
	MOUNT_POSTRENDERCONTEXTINITIALIZED_HOOK(HookFunc::PostRenderContextInitialized, "Editor::InitializeForRender")
	MOUNT_PRERENDERCONTEXTINRELEASED_HOOK(HookFunc::PreRenderContextReleased, "Editor::ReleaseForRender")
	MOUNT_POSTRENDERERSWAPBUFFER_HOOK(HookFunc::PostRendererSwapBuffer, "Editor::GUI::SwapBuffer")
	MOUNT_PRERENDERERENDRENDERFRAME_HOOK(HookFunc::PreRendererEndRenderFrame, "Editor::GUI::CreateFrontDrawData")
	MOUNT_POSTRENDERERBEGINRENDERFRAME_HOOK(HookFunc::PostRendererBeginRenderFrame, "Editor::GUI::ReleaseFrontDrawData")
	MOUNT_SHOULDWAKEUPRENDERTHREAD_HOOK(HookFunc::ShouldWakeupRenderThread, "Editor::GUI::HasRenderDrawData")
	MOUNT_SHOULDSUBMITSCENECAMERAPASS_HOOK(HookFunc::ShouldSubmitSceneCameraPass, "Editor::GUI::GetGameViewportPanelIsVisable")
	MOUNT_PRERENDERPIPELINEEXECUTE_HOOK(HookFunc::PreRenderPipelineExecute, "Editor::SubmitCameraPass | Editor::GUI::NewFrame")
	MOUNT_POSTRENDERERPARSECOMMAND_HOOK(HookFunc::PostRendererParseCommand, "Editor::GUI::Draw | Editor::GUI::ReleaseBackDrawData")
	MOUNT_POSTCHRONOMETERTICK_HOOK(HookFunc::PostChronometerTick, "Editor::Profiler::UploadTimeState")
	MOUNT_POSTLOG_HOOK(HookFunc::PostLog, "Editor::GUI::Console")
	MOUNT_TAKEGAMEPLAYREQUEST_HOOK(HookFunc::TakeGameplayRequest, "Editor::StateMachine::TakeGameplayRequest")
	MOUNT_COMPLETEGAMEPLAYREQUEST_HOOK(HookFunc::CompleteGameplayRequest, "Editor::StateMachine::CompleteGameplayRequest")
	MOUNT_SHOULDRUNGAMEPLAY_HOOK(HookFunc::ShouldRunGameplay, "Editor::ShouldRunGameplay")
	MOUNT_TERMINATERENDERPIPELINESUBMITFINALBLIT_HOOK(HookFunc::TerminateRenderPipelineSubmitFinalBlit,"Editor::TerminateRenderPipelineSubmitFinalBlit")
}

template<>
Pitaya::Editor::Editor& EDITOR_CALL Pitaya::Core::Singleton<Pitaya::Editor::Editor>::Instance()
{
	static Pitaya::Editor::Editor instance;
	return instance;
}
