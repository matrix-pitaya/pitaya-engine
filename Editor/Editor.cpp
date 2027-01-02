#include<Editor/Editor.h>
#include<IO/Common/FuncTable.h>
#include<Event/Common/FuncTable.h>
#include<Render/RenderPipeline.h>
#include<Physics/Frontend/PhysicsSimulator.h>
#include<Time/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>
#include<Core/Utils/Path.h>
#include<Core/Utils/System.h>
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
	
	return profiler.Initialize() && camera.Initialize_Main() && gui.Initialize_Main(nativeWindow);
}
bool Pitaya::Editor::Editor::Initialize_Render(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle rtHandle)
{
	return camera.Initialize_Render() && gui.Initialize_Render(rtHandle, camera.renderTarget.FinalFrameBufferHandle);
}
void Pitaya::Editor::Editor::Release_Main()
{
	profiler.Release();
	if (mouseScrollToken.Handle())
	{
		Pitaya::Event::UnSubscribe(mouseScrollToken);
		mouseScrollToken = {};
	}
	if (mouseCurrsorMoveToken.Handle())
	{
		Pitaya::Event::UnSubscribe(mouseCurrsorMoveToken);
		mouseCurrsorMoveToken = {};
	}
	camera.Release_Main();
	gui.Release_Main();
	scriptCompiler.Release();
}
void Pitaya::Editor::Editor::Release_Render()
{
	camera.Release_Render();
	gui.Release_Render();
}
void Pitaya::Editor::Editor::BeginFrame()
{
	profiler.BeginFrame();
	gui.ApplySceneRequest();
}
void Pitaya::Editor::Editor::FixedUpdate()
{

}
void Pitaya::Editor::Editor::Update()
{
	const auto changes = Pitaya::IO::GetFileChanges();
	if (!changes.empty())
	{
		gui.panels.projectPanel.ProcessFileChanges(changes);
		const auto scripts = Pitaya::Core::PathKey(Pitaya::IO::GetRoot(Pitaya::IO::Directory::Script));
		const auto affectsScripts = [&](const std::filesystem::path& path, Pitaya::IO::FileChangeType type)
		{
			if (path.empty())
				return false;

			const auto relative = Pitaya::Core::PathKey(path).lexically_relative(scripts);
			if (relative.empty() || *relative.begin() == "..")
				return false;

			// A removed or renamed directory may contain scripts even if its name has an extension.
			return type != Pitaya::IO::FileChangeType::Modified || relative.extension() == ".cs";
		};
		for (const auto& change : changes)
		{
			if (change.Type == Pitaya::IO::FileChangeType::Rescan ||
				affectsScripts(change.Path, change.Type) || affectsScripts(change.Previous, change.Type))
			{
				scriptCompiler.NotifySourcesChanged();
				break;
			}
		}
	}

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
			Pitaya::Editor::Editor::Instance().Update();
		}
		static void PreLateUpdate()
		{
			Pitaya::Editor::Editor::Instance().LateUpdate();
		}
		static void PreEndFrame()
		{
			Pitaya::Editor::Editor::Instance().EndFrame();
		}
		static bool PreRendererStartup(void* nativeWindow) noexcept
		{
			try
			{
				return Pitaya::Editor::Editor::Instance().Initialize_Main(nativeWindow);
			}
			catch (...)
			{
				Pitaya::Log::Error("Editor main-thread initialization failed.");
				return false;
			}
		}
		static void PostRendererShutdown() noexcept
		{
			try
			{
				Pitaya::Editor::Editor::Instance().Release_Main();
			}
			catch (...)
			{
				Pitaya::Log::Error("Editor main-thread release failed.");
			}
		}
		static bool PostRenderContextInitialized(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle rtHandle) noexcept
		{
			try
			{
				return Pitaya::Editor::Editor::Instance().Initialize_Render(rtHandle);
			}
			catch (...)
			{
				Pitaya::Log::Error("Editor render-thread initialization failed.");
				return false;
			}
		}
		static void PreRenderContextRelease() noexcept
		{
			try
			{
				Pitaya::Editor::Editor::Instance().Release_Render();
			}
			catch (...)
			{
				Pitaya::Log::Error("Editor render-thread release failed.");
			}
		}
		static void PostRenderPacketSwapBuffer()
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
		static bool HasAdditionalDrawData()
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

			// Submit the editor camera pass for the Scene viewport.
			if (editor.gui.panels.sceneViewportPanel.GetIsVisable())
			{
				// TODO Add a render object for the editor grid.
				if (editor.gui.context.GizmoState.ShowGrid)
				{
					//renderPipeline->AddRenderObject();
				}

				renderPipeline->AddRenderPass(passkey,
					editor.camera.GetCameraSnapshot(), editor.camera.GetPostProcessSettings(),
					editor.camera.GetCullingMask(), editor.camera.GetNativeRenderTarget(),
					editor.camera.GetCameraState().NearClip, editor.camera.GetCameraState().FarClip);
			}

			// Build the editor UI for this frame.
			editor.gui.NewFrame();
		}
		static void PostRenderPacketParseCommand()
		{
			auto& editor = Pitaya::Editor::Editor::Instance();
			editor.gui.drawer.Draw(Pitaya::Core::PassKey<Pitaya::Editor::Editor>());
			editor.gui.drawer.ReleaseBackDrawData(Pitaya::Core::PassKey<Pitaya::Editor::Editor>());
		}
		static bool ShouldWatchFiles() noexcept
		{
			return true;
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
		static bool ShouldSkipFinalBlit()
		{
			return true;	// ImGui draws the main render target into the default framebuffer when the editor is attached.
		}
	};

	MOUNT_PREBEGINFRAME_HOOK(HookFunc::PreBeginFrame, "Editor::BeginFrame")
	MOUNT_PREFIXEDUPDATE_HOOK(HookFunc::PreFixedUpdate, "Editor::FixedUpdate")
	MOUNT_PREUPDATE_HOOK(HookFunc::PreUpdate, "Editor::Update")
	MOUNT_PRELATEUPDATE_HOOK(HookFunc::PreLateUpdate, "Editor::LateUpdate")
	MOUNT_PREENDFRAME_HOOK(HookFunc::PreEndFrame, "Editor::EndFrame")
	MOUNT_PRERENDERERSTARTUP_HOOK(HookFunc::PreRendererStartup, "Editor::Initialize_Main")
	MOUNT_POSTRENDERERSHUTDOWN_HOOK(HookFunc::PostRendererShutdown, "Editor::Release_Main")
	MOUNT_POSTRENDERCONTEXTINITIALIZED_HOOK(HookFunc::PostRenderContextInitialized, "Editor::Initialize_Render")
	MOUNT_PRERENDERCONTEXTRELEASE_HOOK(HookFunc::PreRenderContextRelease, "Editor::Release_Render")
	MOUNT_POSTRENDERPACKETSWAPBUFFER_HOOK(HookFunc::PostRenderPacketSwapBuffer, "Editor::GUI::Drawer::SwapBuffer")
	MOUNT_PRERENDERERENDRENDERFRAME_HOOK(HookFunc::PreRendererEndRenderFrame, "Editor::GUI::Drawer::CreateFrontDrawData")
	MOUNT_POSTRENDERERBEGINRENDERFRAME_HOOK(HookFunc::PostRendererBeginRenderFrame, "Editor::GUI::Drawer::ReleaseFrontDrawData")
	MOUNT_HASADDITIONALDRAWDATA_HOOK(HookFunc::HasAdditionalDrawData, "Editor::GUI::Drawer::HasRenderDrawData")
	MOUNT_SHOULDSUBMITSCENECAMERAPASS_HOOK(HookFunc::ShouldSubmitSceneCameraPass, "Editor::GameViewportPanel::GetIsVisable")
	MOUNT_PRERENDERPIPELINEEXECUTE_HOOK(HookFunc::PreRenderPipelineExecute, "RenderPipeline::AddRenderPass | Editor::GUI::NewFrame")
	MOUNT_POSTRENDERPACKETPARSECOMMAND_HOOK(HookFunc::PostRenderPacketParseCommand, "Editor::GUI::Drawer::Draw | Editor::GUI::Drawer::ReleaseBackDrawData")
	MOUNT_SHOULDWATCHFILES_HOOK(HookFunc::ShouldWatchFiles, "Editor::ShouldWatchFiles")
	MOUNT_POSTCHRONOMETERTICK_HOOK(HookFunc::PostChronometerTick, "Editor::Profiler::SetTimeState")
	MOUNT_POSTLOG_HOOK(HookFunc::PostLog, "Editor::ConsolePanel::Console")
	MOUNT_TAKEGAMEPLAYREQUEST_HOOK(HookFunc::TakeGameplayRequest, "Editor::StateMachine::TakeGameplayRequest")
	MOUNT_COMPLETEGAMEPLAYREQUEST_HOOK(HookFunc::CompleteGameplayRequest, "Editor::StateMachine::CompleteGameplayRequest")
	MOUNT_SHOULDRUNGAMEPLAY_HOOK(HookFunc::ShouldRunGameplay, "Editor::StateMachine::ShouldRunGameplay")
	MOUNT_SHOULDSKIPFINALBLIT_HOOK(HookFunc::ShouldSkipFinalBlit, "Editor::ShouldSkipFinalBlit")
}

template<>
Pitaya::Editor::Editor& EDITOR_CALL Pitaya::Core::Singleton<Pitaya::Editor::Editor>::Instance()
{
	static Pitaya::Editor::Editor instance;
	return instance;
}
