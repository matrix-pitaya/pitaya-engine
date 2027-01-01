#pragma once

#include<Hook/HookPoint.h>
#include<cstdio>

#define MOUNT_PREBEGINFRAME_HOOK(func,name) do { Pitaya::Engine::Global_PreBeginFrame_Hook.Func = func; Pitaya::Engine::Global_PreBeginFrame_Hook.Name = name; } while(false);
#define MOUNT_PREFIXEDUPDATE_HOOK(func,name)  do { Pitaya::Engine::Global_PreFixedUpdate_Hook.Func = func; Pitaya::Engine::Global_PreFixedUpdate_Hook.Name = name; } while(false);
#define MOUNT_PREUPDATE_HOOK(func,name)  do { Pitaya::Engine::Global_PreUpdate_Hook.Func = func; Pitaya::Engine::Global_PreUpdate_Hook.Name = name; } while(false);
#define MOUNT_PRELATEUPDATE_HOOK(func,name)  do { Pitaya::Engine::Global_PreLateUpdate_Hook.Func = func; Pitaya::Engine::Global_PreLateUpdate_Hook.Name = name; } while(false);
#define MOUNT_PREENDFRAME_HOOK(func,name)  do { Pitaya::Engine::Global_PreEndFrame_Hook.Func = func; Pitaya::Engine::Global_PreEndFrame_Hook.Name = name; } while(false);
#define MOUNT_PRERENDERERSTARTUP_HOOK(func,name) do { Pitaya::Engine::Global_PreRendererStartup_Hook.Func = func; Pitaya::Engine::Global_PreRendererStartup_Hook.Name = name; } while(false);
#define MOUNT_POSTRENDERERSHUTDOWN_HOOK(func,name) do { Pitaya::Engine::Global_PostRendererShutdown_Hook.Func = func; Pitaya::Engine::Global_PostRendererShutdown_Hook.Name = name; } while(false);
#define MOUNT_POSTRENDERPACKETPARSECOMMAND_HOOK(func,name) do { Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook.Func = func; Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook.Name = name; } while(false);
#define MOUNT_POSTRENDERPACKETSWAPBUFFER_HOOK(func,name) do { Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook.Func = func; Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook.Name = name; } while(false);
#define MOUNT_POSTRENDERERBEGINRENDERFRAME_HOOK(func,name)do { Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook.Func = func; Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook.Name = name; } while(false);
#define MOUNT_PRERENDERERENDRENDERFRAME_HOOK(func,name) do { Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook.Func = func; Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook.Name = name; } while(false);
#define MOUNT_POSTRENDERCONTEXTINITIALIZED_HOOK(func,name) do { Pitaya::Engine::Global_PostRenderContextInitialized_Hook.Func = func; Pitaya::Engine::Global_PostRenderContextInitialized_Hook.Name = name; } while(false);
#define MOUNT_PRERENDERCONTEXTRELEASE_HOOK(func,name) do { Pitaya::Engine::Global_PreRenderContextRelease_Hook.Func = func; Pitaya::Engine::Global_PreRenderContextRelease_Hook.Name = name; } while(false);
#define MOUNT_PRERENDERPIPELINEEXECUTE_HOOK(func,name) do { Pitaya::Engine::Global_PreRenderPipelineExecute_Hook.Func = func; Pitaya::Engine::Global_PreRenderPipelineExecute_Hook.Name = name; } while(false);
#define MOUNT_HASADDITIONALDRAWDATA_HOOK(func,name) do { Pitaya::Engine::Global_HasAdditionalDrawData_Hook.Func = func; Pitaya::Engine::Global_HasAdditionalDrawData_Hook.Name = name; } while(false);
#define MOUNT_SHOULDSUBMITSCENECAMERAPASS_HOOK(func,name) do { Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook.Func = func; Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook.Name = name; } while(false);
#define MOUNT_SHOULDSKIPFINALBLIT_HOOK(func,name) do { Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook.Func = func; Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook.Name = name; } while(false);
#define MOUNT_SHOULDWATCHFILES_HOOK(func,name) do { Pitaya::Engine::Global_ShouldWatchFiles_Hook.Func = func; Pitaya::Engine::Global_ShouldWatchFiles_Hook.Name = name; } while(false);
#define MOUNT_POSTCHRONOMETERTICK_HOOK(func,name) do { Pitaya::Engine::Global_PostChronometerTick_Hook.Func = func; Pitaya::Engine::Global_PostChronometerTick_Hook.Name = name; } while(false);
#define MOUNT_POSTLOG_HOOK(func,name) do { Pitaya::Engine::Global_PostLog_Hook.Func = func; Pitaya::Engine::Global_PostLog_Hook.Name = name; } while(false);
#define MOUNT_TAKEGAMEPLAYREQUEST_HOOK(func,name) do { Pitaya::Engine::Global_TakeGameplayRequest_Hook.Func = func; Pitaya::Engine::Global_TakeGameplayRequest_Hook.Name = name; } while(false);
#define MOUNT_COMPLETEGAMEPLAYREQUEST_HOOK(func,name) do { Pitaya::Engine::Global_CompleteGameplayRequest_Hook.Func = func; Pitaya::Engine::Global_CompleteGameplayRequest_Hook.Name = name; } while(false);
#define MOUNT_SHOULDRUNGAMEPLAY_HOOK(func,name) do { Pitaya::Engine::Global_ShouldRunGameplay_Hook.Func = func; Pitaya::Engine::Global_ShouldRunGameplay_Hook.Name = name; } while(false);


#define INVOKE_PREBEGINFRAME_HOOK if(Pitaya::Engine::Global_PreBeginFrame_Hook.Func) { Pitaya::Engine::Global_PreBeginFrame_Hook.Func(); }
#define INVOKE_PREFIXEDUPDATE_HOOK if(Pitaya::Engine::Global_PreFixedUpdate_Hook.Func) { Pitaya::Engine::Global_PreFixedUpdate_Hook.Func(); }
#define INVOKE_PREUPDATE_HOOK if(Pitaya::Engine::Global_PreUpdate_Hook.Func) { Pitaya::Engine::Global_PreUpdate_Hook.Func(); }
#define INVOKE_PRELATEUPDATE_HOOK if(Pitaya::Engine::Global_PreLateUpdate_Hook.Func) { Pitaya::Engine::Global_PreLateUpdate_Hook.Func(); }
#define INVOKE_PREENDFRAME_HOOK if(Pitaya::Engine::Global_PreEndFrame_Hook.Func) { Pitaya::Engine::Global_PreEndFrame_Hook.Func(); }
#define INVOKE_PRERENDERERSTARTUP_HOOK(NativeWindow) (Pitaya::Engine::Global_PreRendererStartup_Hook.Func ? Pitaya::Engine::Global_PreRendererStartup_Hook.Func(NativeWindow) : true)
#define INVOKE_POSTRENDERERSHUTDOWN_HOOK if(Pitaya::Engine::Global_PostRendererShutdown_Hook.Func) { Pitaya::Engine::Global_PostRendererShutdown_Hook.Func(); }
#define INVOKE_POSTRENDERPACKETPARSECOMMAND_HOOK if(Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook.Func) { Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook.Func(); }
#define INVOKE_POSTRENDERPACKETSWAPBUFFER_HOOK if(Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook.Func) { Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook.Func(); }
#define INVOKE_POSTRENDERERBEGINRENDERFRAME_HOOK if(Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook.Func){ Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook.Func(); } 
#define INVOKE_PRERENDERERENDRENDERFRAME_HOOK if(Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook.Func) { Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook.Func(); }
#define INVOKE_POSTRENDERCONTEXTINITIALIZED_HOOK(RtHandle) (Pitaya::Engine::Global_PostRenderContextInitialized_Hook.Func ? Pitaya::Engine::Global_PostRenderContextInitialized_Hook.Func(RtHandle) : true)
#define INVOKE_PRERENDERCONTEXTRELEASE_HOOK if(Pitaya::Engine::Global_PreRenderContextRelease_Hook.Func) { Pitaya::Engine::Global_PreRenderContextRelease_Hook.Func(); }
#define INVOKE_PRERENDERPIPELINEEXECUTE_HOOK(PassKey, RenderPipeline) if(Pitaya::Engine::Global_PreRenderPipelineExecute_Hook.Func) { Pitaya::Engine::Global_PreRenderPipelineExecute_Hook.Func(PassKey, RenderPipeline); }
#define INVOKE_HASADDITIONALDRAWDATA_HOOK (Pitaya::Engine::Global_HasAdditionalDrawData_Hook.Func ? Pitaya::Engine::Global_HasAdditionalDrawData_Hook.Func() : false)
#define INVOKE_SHOULDSUBMITSCENECAMERAPASS_HOOK (Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook.Func ? Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook.Func() : true)
#define INVOKE_SHOULDSKIPFINALBLIT_HOOK (Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook.Func ? Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook.Func() : false)
#define INVOKE_SHOULDWATCHFILES_HOOK (Pitaya::Engine::Global_ShouldWatchFiles_Hook.Func ? Pitaya::Engine::Global_ShouldWatchFiles_Hook.Func() : false)
#define INVOKE_POSTCHRONOMETERTICK_HOOK if(Pitaya::Engine::Global_PostChronometerTick_Hook.Func) { Pitaya::Engine::Global_PostChronometerTick_Hook.Func(); }
#define INVOKE_POSTLOG_HOOK(Level,Message) if(Pitaya::Engine::Global_PostLog_Hook.Func) { Pitaya::Engine::Global_PostLog_Hook.Func(Level,Message); }
#define INVOKE_TAKEGAMEPLAYREQUEST_HOOK ((Pitaya::Engine::Global_TakeGameplayRequest_Hook.Func != nullptr) ? Pitaya::Engine::Global_TakeGameplayRequest_Hook.Func() : Pitaya::Engine::GameplayRequest::None)
#define INVOKE_COMPLETEGAMEPLAYREQUEST_HOOK(request,success) if(Pitaya::Engine::Global_CompleteGameplayRequest_Hook.Func) { Pitaya::Engine::Global_CompleteGameplayRequest_Hook.Func(request,success); }
#define INVOKE_SHOULDRUNGAMEPLAY_HOOK (Pitaya::Engine::Global_ShouldRunGameplay_Hook.Func ? Pitaya::Engine::Global_ShouldRunGameplay_Hook.Func() : true)


#define DISCARD_HOOK                                                                                                                                                            \
    do                                                                                                                                                                          \
    {                                                                                                                                                                           \
        Pitaya::Engine::Global_PreBeginFrame_Hook.Func = nullptr; Pitaya::Engine::Global_PreBeginFrame_Hook.Name = nullptr;                                                     \
        Pitaya::Engine::Global_PreFixedUpdate_Hook.Func = nullptr; Pitaya::Engine::Global_PreFixedUpdate_Hook.Name = nullptr;                                                   \
        Pitaya::Engine::Global_PreUpdate_Hook.Func = nullptr; Pitaya::Engine::Global_PreUpdate_Hook.Name = nullptr;                                                             \
        Pitaya::Engine::Global_PreLateUpdate_Hook.Func = nullptr; Pitaya::Engine::Global_PreLateUpdate_Hook.Name = nullptr;                                                     \
        Pitaya::Engine::Global_PreEndFrame_Hook.Func = nullptr; Pitaya::Engine::Global_PreEndFrame_Hook.Name = nullptr;                                                         \
        Pitaya::Engine::Global_PreRendererStartup_Hook.Func = nullptr; Pitaya::Engine::Global_PreRendererStartup_Hook.Name = nullptr;                                           \
        Pitaya::Engine::Global_PostRendererShutdown_Hook.Func = nullptr; Pitaya::Engine::Global_PostRendererShutdown_Hook.Name = nullptr;                                       \
        Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook.Func = nullptr; Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook.Name = nullptr;                       \
        Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook.Func = nullptr; Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook.Name = nullptr;                           \
        Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook.Func = nullptr; Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook.Name = nullptr;                       \
        Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook.Func = nullptr; Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook.Name = nullptr;                             \
        Pitaya::Engine::Global_PostRenderContextInitialized_Hook.Func = nullptr; Pitaya::Engine::Global_PostRenderContextInitialized_Hook.Name = nullptr;                       \
        Pitaya::Engine::Global_PreRenderContextRelease_Hook.Func = nullptr; Pitaya::Engine::Global_PreRenderContextRelease_Hook.Name = nullptr;                                 \
        Pitaya::Engine::Global_PreRenderPipelineExecute_Hook.Func = nullptr; Pitaya::Engine::Global_PreRenderPipelineExecute_Hook.Name = nullptr;                               \
        Pitaya::Engine::Global_HasAdditionalDrawData_Hook.Func = nullptr; Pitaya::Engine::Global_HasAdditionalDrawData_Hook.Name = nullptr;                                     \
        Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook.Func = nullptr; Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook.Name = nullptr;                         \
        Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook.Func = nullptr; Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook.Name = nullptr;                                         \
        Pitaya::Engine::Global_ShouldWatchFiles_Hook.Func = nullptr; Pitaya::Engine::Global_ShouldWatchFiles_Hook.Name = nullptr;                                               \
        Pitaya::Engine::Global_PostChronometerTick_Hook.Func = nullptr; Pitaya::Engine::Global_PostChronometerTick_Hook.Name = nullptr;                                         \
        Pitaya::Engine::Global_PostLog_Hook.Func = nullptr; Pitaya::Engine::Global_PostLog_Hook.Name = nullptr;                                                                 \
        Pitaya::Engine::Global_TakeGameplayRequest_Hook.Func = nullptr; Pitaya::Engine::Global_TakeGameplayRequest_Hook.Name = nullptr;                                             \
        Pitaya::Engine::Global_CompleteGameplayRequest_Hook.Func = nullptr; Pitaya::Engine::Global_CompleteGameplayRequest_Hook.Name = nullptr;                                     \
        Pitaya::Engine::Global_ShouldRunGameplay_Hook.Func = nullptr; Pitaya::Engine::Global_ShouldRunGameplay_Hook.Name = nullptr;                                               \
    } while (false);


#define HOOK_STATE                                                                            \
    []() -> const char*                                                                       \
    {                                                                                         \
        static char buffer[4096] = {};                                                        \
        sprintf_s(buffer, sizeof(buffer),                                                     \
            "Hook Name                                  State\n"                                     \
            "PreBeginFrame                              %s\n"                                        \
            "PreFixedUpdate                             %s\n"                                        \
            "PreUpdate                                  %s\n"                                        \
            "PreLateUpdate                              %s\n"                                        \
            "PreEndFrame                                %s\n"                                        \
            "PreRendererStartup                         %s\n"                                        \
            "PostRendererShutdown                       %s\n"                                        \
            "PostRenderPacketParseCommand               %s\n"                                        \
            "PostRenderPacketSwapBuffer                 %s\n"                                        \
            "PostRendererBeginRenderFrame               %s\n"                                        \
            "PreRendererEndRenderFrame                  %s\n"                                        \
            "PostRenderContextInitialized               %s\n"                                        \
            "PreRenderContextRelease                    %s\n"                                        \
            "PreRenderPipelineExecute                   %s\n"                                        \
            "HasAdditionalDrawData                      %s\n"                                        \
            "ShouldSubmitSceneCameraPass                %s\n"                                        \
            "ShouldSkipFinalBlit                        %s\n"                                        \
            "ShouldWatchFiles                           %s\n"                                        \
            "PostChronometerTick                        %s\n"                                        \
            "PostLog                                    %s\n"                                        \
            "TakeGameplayRequest                        %s\n"                                        \
            "CompleteGameplayRequest                    %s\n"                                        \
            "ShouldRunGameplay                          %s\n",                                       \
            Pitaya::Engine::Global_PreBeginFrame_Hook.Func ? (Pitaya::Engine::Global_PreBeginFrame_Hook.Name ? Pitaya::Engine::Global_PreBeginFrame_Hook.Name : "UnNamed") : "Unmounted",                                                                               \
            Pitaya::Engine::Global_PreFixedUpdate_Hook.Func ? (Pitaya::Engine::Global_PreFixedUpdate_Hook.Name ? Pitaya::Engine::Global_PreFixedUpdate_Hook.Name : "UnNamed") : "Unmounted",                                                                            \
            Pitaya::Engine::Global_PreUpdate_Hook.Func ? (Pitaya::Engine::Global_PreUpdate_Hook.Name ? Pitaya::Engine::Global_PreUpdate_Hook.Name : "UnNamed") : "Unmounted",                                                                                           \
            Pitaya::Engine::Global_PreLateUpdate_Hook.Func ? (Pitaya::Engine::Global_PreLateUpdate_Hook.Name ? Pitaya::Engine::Global_PreLateUpdate_Hook.Name : "UnNamed") : "Unmounted",                                                                               \
            Pitaya::Engine::Global_PreEndFrame_Hook.Func ? (Pitaya::Engine::Global_PreEndFrame_Hook.Name ? Pitaya::Engine::Global_PreEndFrame_Hook.Name : "UnNamed") : "Unmounted",                                                                                     \
            Pitaya::Engine::Global_PreRendererStartup_Hook.Func ? (Pitaya::Engine::Global_PreRendererStartup_Hook.Name ? Pitaya::Engine::Global_PreRendererStartup_Hook.Name : "UnNamed") : "Unmounted",                                                                \
            Pitaya::Engine::Global_PostRendererShutdown_Hook.Func ? (Pitaya::Engine::Global_PostRendererShutdown_Hook.Name ? Pitaya::Engine::Global_PostRendererShutdown_Hook.Name : "UnNamed") : "Unmounted",                                                          \
            Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook.Func ? (Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook.Name ? Pitaya::Engine::Global_PostRenderPacketParseCommand_Hook.Name : "UnNamed") : "Unmounted",                                  \
            Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook.Func ? (Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook.Name ? Pitaya::Engine::Global_PostRenderPacketSwapBuffer_Hook.Name : "UnNamed") : "Unmounted",                                        \
            Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook.Func ? (Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook.Name ? Pitaya::Engine::Global_PostRendererBeginRenderFrame_Hook.Name : "UnNamed") : "Unmounted",                                  \
            Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook.Func ? (Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook.Name ? Pitaya::Engine::Global_PreRendererEndRenderFrame_Hook.Name : "UnNamed") : "Unmounted",                                           \
            Pitaya::Engine::Global_PostRenderContextInitialized_Hook.Func ? (Pitaya::Engine::Global_PostRenderContextInitialized_Hook.Name ? Pitaya::Engine::Global_PostRenderContextInitialized_Hook.Name : "UnNamed") : "Unmounted",                                  \
            Pitaya::Engine::Global_PreRenderContextRelease_Hook.Func ? (Pitaya::Engine::Global_PreRenderContextRelease_Hook.Name ? Pitaya::Engine::Global_PreRenderContextRelease_Hook.Name : "UnNamed") : "Unmounted",                                                 \
            Pitaya::Engine::Global_PreRenderPipelineExecute_Hook.Func ? (Pitaya::Engine::Global_PreRenderPipelineExecute_Hook.Name ? Pitaya::Engine::Global_PreRenderPipelineExecute_Hook.Name : "UnNamed") : "Unmounted",                                              \
            Pitaya::Engine::Global_HasAdditionalDrawData_Hook.Func ? (Pitaya::Engine::Global_HasAdditionalDrawData_Hook.Name ? Pitaya::Engine::Global_HasAdditionalDrawData_Hook.Name : "UnNamed") : "Unmounted",                                                       \
            Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook.Func ? (Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook.Name ? Pitaya::Engine::Global_ShouldSubmitSceneCameraPass_Hook.Name : "UnNamed") : "Unmounted",                                     \
            Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook.Func ? (Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook.Name ? Pitaya::Engine::Global_ShouldSkipFinalBlit_Hook.Name : "UnNamed") : "Unmounted",                                                             \
            Pitaya::Engine::Global_ShouldWatchFiles_Hook.Func ? (Pitaya::Engine::Global_ShouldWatchFiles_Hook.Name ? Pitaya::Engine::Global_ShouldWatchFiles_Hook.Name : "UnNamed") : "Unmounted",                                                                      \
            Pitaya::Engine::Global_PostChronometerTick_Hook.Func ? (Pitaya::Engine::Global_PostChronometerTick_Hook.Name ? Pitaya::Engine::Global_PostChronometerTick_Hook.Name : "UnNamed") : "Unmounted",                                                             \
            Pitaya::Engine::Global_PostLog_Hook.Func ? (Pitaya::Engine::Global_PostLog_Hook.Name ? Pitaya::Engine::Global_PostLog_Hook.Name : "UnNamed") : "Unmounted",                                                                                                 \
            Pitaya::Engine::Global_TakeGameplayRequest_Hook.Func ? (Pitaya::Engine::Global_TakeGameplayRequest_Hook.Name ? Pitaya::Engine::Global_TakeGameplayRequest_Hook.Name : "UnNamed") : "Unmounted",                                                    \
            Pitaya::Engine::Global_CompleteGameplayRequest_Hook.Func ? (Pitaya::Engine::Global_CompleteGameplayRequest_Hook.Name ? Pitaya::Engine::Global_CompleteGameplayRequest_Hook.Name : "UnNamed") : "Unmounted",                                        \
            Pitaya::Engine::Global_ShouldRunGameplay_Hook.Func ? (Pitaya::Engine::Global_ShouldRunGameplay_Hook.Name ? Pitaya::Engine::Global_ShouldRunGameplay_Hook.Name : "UnNamed") : "Unmounted"                                                           \
        );                                                                                                                                                                                                                                                              \
        return buffer;                                                                                                                                                                                                                                                  \
    }()
