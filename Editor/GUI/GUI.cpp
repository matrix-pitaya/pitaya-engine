#include<Editor/GUI/GUI.h>
#include<Editor/GUI/FileDialog/Tinyfiledialogs/tinyfiledialogs.h>
#include<Editor/GUI/ImGui/imgui.h>
#include<Editor/GUI/ImGui/imgui_internal.h>
#include<Editor/GUI/IconFontCppHeaders/IconsFontAwesome6.h>
#include<Editor/StateMachine/StateMachine.h>
#include<Editor/Editor.h>
#include<Graphic/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>
#include<Runtime/Common/FuncTable.h>
#include<Core/Color/Color.h>
#include<Core/Utils/Memory.h>
#include<Core/Utils/Path.h>
#include<Core/Utils/String.h>
#include<IO/Common/FuncTable.h>
#include<Core/Utils/System.h>
#include<Application/Built-in.h>
#include<Hook/def.h>

#if defined(PITAYA_WINDOW_GLFW) && defined(PITAYA_GRAPHICS_OPENGL)
#include<Editor/GUI/ImGui/Backends/imgui_impl_glfw.h>
#include<Editor/GUI/ImGui/Backends/imgui_impl_opengl3.h>

#include<GL/glew.h>
#include<GLFW/glfw3.h>
#endif

#include<eastl/string.h>
#include<mimalloc.h>
#include<cmath>
#include<exception>
#include<stdexcept>
#include<iostream>
#include<cstdio>
#include<filesystem>
#include<utility>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

namespace
{
#if defined(PITAYA_PLATFORM_WINDOWS)
	FILE* ConsoleOutStream = nullptr;
	FILE* ConsoleInStream = nullptr;
	FILE* ConsoleErrStream = nullptr;
	bool IsConsoleAllocated = false;

	bool OpenConsole()
	{
		// Reuse the console if it already exists.
		if (IsConsoleAllocated)
		{
			HWND consoleWindow = GetConsoleWindow();
			if (consoleWindow != nullptr)
			{
				ShowWindow(consoleWindow, SW_SHOW); // Show the existing window.
			}
			return true;
		}

		// Allocate one console for the lifetime of the engine.
		AllocConsole();
		IsConsoleAllocated = true;

		// Redirect the C standard streams to the console.
		freopen_s(&ConsoleOutStream, "CONOUT$", "w", stdout);
		freopen_s(&ConsoleErrStream, "CONOUT$", "w", stderr);
		freopen_s(&ConsoleInStream, "CONIN$", "r", stdin);

		// Clear the C++ stream error flags.
		std::cout.clear();
		std::clog.clear();
		std::cerr.clear();
		std::cin.clear();

		// Use UTF-8 so the console displays Chinese text correctly.
		SetConsoleOutputCP(CP_UTF8);

		// Enable ANSI colors in the console.
		HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
		if (hOut != INVALID_HANDLE_VALUE)
		{
			DWORD dwMode = 0;
			if (GetConsoleMode(hOut, &dwMode))
			{
				// Preserve the current mode and enable virtual terminal processing.
				dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
				SetConsoleMode(hOut, dwMode);
			}
		}

		// Disable Quick Edit so selecting console text cannot stall the engine.
		HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
		if (hIn != INVALID_HANDLE_VALUE)
		{
			DWORD dwInMode = 0;
			if (GetConsoleMode(hIn, &dwInMode))
			{
				// Windows requires ENABLE_EXTENDED_FLAGS to disable Quick Edit.
				dwInMode &= ~ENABLE_QUICK_EDIT_MODE;
				dwInMode |= ENABLE_EXTENDED_FLAGS;
				SetConsoleMode(hIn, dwInMode);
			}
		}

		// Disable the Close button and set the console title.
		HWND consoleWindow = GetConsoleWindow();
		if (consoleWindow != nullptr)
		{
			HMENU hMenu = GetSystemMenu(consoleWindow, FALSE);
			if (hMenu != nullptr)
			{
				DeleteMenu(hMenu, SC_CLOSE, MF_BYCOMMAND);
			}
			SetConsoleTitleA("Pitaya Engine Console");
		}
		return true;
	}
	bool CloseConsole()
	{
		HWND consoleWindow = GetConsoleWindow();
		if (consoleWindow == nullptr) { return true; }

		// Keep the console allocated so background threads can still write to stdout.
		ShowWindow(consoleWindow, SW_HIDE);
		return true;
	}
#endif
}

bool Pitaya::Editor::GUI::Initialize_Main(void* nativeWindow)
{
	IMGUI_CHECKVERSION();
	imGuiContext = ImGui::CreateContext();
	ImGui::SetCurrentContext(imGuiContext);
	SetStyle();
#if defined(PITAYA_WINDOW_GLFW) && defined(PITAYA_GRAPHICS_OPENGL)
	if (!ImGui_ImplGlfw_InitForOpenGL(static_cast<GLFWwindow*>(nativeWindow), true))
		return false;
#endif
	return drawer.Initialize(nativeWindow);
}
bool Pitaya::Editor::GUI::Initialize_Render(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle gameRtHandle, Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle editorRtHandle)
{
	ImGui::SetCurrentContext(imGuiContext);
#if defined(PITAYA_GRAPHICS_OPENGL)
	if (!ImGui_ImplOpenGL3_Init("#version 130") || !ImGui_ImplOpenGL3_CreateDeviceObjects())
		return false;
#endif
	Pitaya::Graphic::FrameBuffer gameRtFrambuffer;
	Pitaya::Graphic::FrameBuffer editorRtFrambuffer;
	if (!Pitaya::Graphic::GetFrameBuffer(gameRtHandle, gameRtFrambuffer) ||
		!Pitaya::Graphic::GetFrameBuffer(editorRtHandle, editorRtFrambuffer))
	{ return false; }
	panels.gameViewportPanel.textureId = reinterpret_cast<void*>(static_cast<uint64_t>(gameRtFrambuffer.ColorAttachmentId));
	panels.sceneViewportPanel.textureId = reinterpret_cast<void*>(static_cast<uint64_t>(editorRtFrambuffer.ColorAttachmentId));
	return true;
}
void Pitaya::Editor::GUI::Release_Main()
{
	panels.inspectorPanel.materialEditor = {};
	if (!imGuiContext)
		return;

	ImGui::SetCurrentContext(imGuiContext);
	drawer.Release();
#if defined(PITAYA_WINDOW_GLFW)
	if (ImGui::GetIO().BackendPlatformUserData)
		ImGui_ImplGlfw_Shutdown();
#endif
	ImGui::DestroyContext(imGuiContext);
	imGuiContext = nullptr;
}
void Pitaya::Editor::GUI::Release_Render()
{
	if (!imGuiContext)
		return;

	ImGui::SetCurrentContext(imGuiContext);
#if defined(PITAYA_GRAPHICS_OPENGL)
	if (ImGui::GetIO().BackendRendererUserData)
		ImGui_ImplOpenGL3_Shutdown();
#endif
	ImGui::SetCurrentContext(nullptr);
}
void Pitaya::Editor::GUI::SetStyle()
{
	static const std::string imguiInPath = Pitaya::Core::ToUTF8(Pitaya::IO::GetRoot(Pitaya::IO::Directory::Workspace) / "imgui.ini");
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = imguiInPath.c_str();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	// io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;	// TODO Synchronize detached windows with the render thread before enabling multiple viewports.
	panels.preferencesPanel.RegisterSettings();
	auto fontRC = Pitaya::Core::LoadBuiltInRC(IDR_FONT_SEGOEUI_TTF);
	ImFontConfig fontConfig;
	fontConfig.FontDataOwnedByAtlas = false;
	io.Fonts->AddFontFromMemoryTTF(const_cast<void*>(fontRC.data), fontRC.size, 16, &fontConfig, io.Fonts->GetGlyphRangesChineseFull());
	ImFontConfig iconsConfig;
	iconsConfig.FontDataOwnedByAtlas = false;
	iconsConfig.MergeMode = true;
	iconsConfig.PixelSnapH = true;
	static const constexpr ImWchar iconsRanges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
	auto iconsRC = Pitaya::Core::LoadBuiltInRC(IDR_FONT_FA_SOLID_900_TTF);
	io.Fonts->AddFontFromMemoryTTF(const_cast<void*>(iconsRC.data), iconsRC.size, 16.0f, &iconsConfig, iconsRanges);

	ImGuiStyle& style = ImGui::GetStyle();
	ImGui::StyleColorsDark();
	style.WindowPadding = ImVec2(8.0f, 8.0f);
	style.FramePadding = ImVec2(6.0f, 3.0f);
	style.ItemSpacing = ImVec2(4.0f, 4.0f);
	style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);

	style.WindowRounding = 0.0f;                   // Square window corners
	style.FrameRounding = 3.0f;                    // Slightly rounded inputs and buttons
	style.PopupRounding = 2.0f;
	style.ScrollbarRounding = 9.0f;                // Rounded scrollbars
	style.GrabRounding = 3.0f;                     // Rounded slider handles
	style.TabRounding = 2.0f;                      // Slightly rounded tabs

	style.WindowBorderSize = 1.0f;
	style.FrameBorderSize = 1.0f;
	style.PopupBorderSize = 1.0f;
	style.TabBorderSize = 0.0f;

	// Smooth lines and filled shapes.
	style.AntiAliasedLines = true;
	style.AntiAliasedFill = true;

	ImVec4 bgColor = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);		// Medium gray
	ImVec4 darkBgColor = ImVec4(0.16f, 0.16f, 0.16f, 1.00f);	// Darker gray for backgrounds and inactive tabs
	ImVec4 groupColor = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);		// Inspector component backgrounds
	ImVec4 frameColor = ImVec4(0.11f, 0.11f, 0.11f, 1.00f);		// Dark fill for recessed inputs
	ImVec4 accentColor = ImVec4(0.24f, 0.52f, 0.88f, 1.00f);
	ImVec4 accentColorHover = ImVec4(0.31f, 0.59f, 0.96f, 1.00f);
	ImVec4 accentColorActive = ImVec4(0.18f, 0.44f, 0.76f, 1.00f);
	ImVec4 textLight = ImVec4(0.85f, 0.85f, 0.85f, 1.00f);
	ImVec4 textDark = ImVec4(0.55f, 0.55f, 0.55f, 1.00f);

	// Text
	style.Colors[ImGuiCol_Text] = textLight;
	style.Colors[ImGuiCol_TextDisabled] = textDark;

	// Backgrounds
	style.Colors[ImGuiCol_WindowBg] = bgColor;
	style.Colors[ImGuiCol_ChildBg] = bgColor;              // Match the parent background in child windows such as Hierarchy.
	style.Colors[ImGuiCol_PopupBg] = darkBgColor;

	// Borders and dividers
	style.Colors[ImGuiCol_Border] = ImVec4(0.13f, 0.13f, 0.13f, 1.00f); // Use a distinct divider between panels.
	style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

	// Input fields and Inspector sliders
	style.Colors[ImGuiCol_FrameBg] = frameColor;
	style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f); // Lighten the field on hover.
	style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.28f, 0.28f, 0.28f, 1.00f);

	// Draggable title bars on docked windows
	style.Colors[ImGuiCol_TitleBg] = darkBgColor;
	style.Colors[ImGuiCol_TitleBgActive] = darkBgColor;
	style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.16f, 0.16f, 0.16f, 0.50f);
	style.Colors[ImGuiCol_MenuBarBg] = darkBgColor;

	// Tabs
	style.Colors[ImGuiCol_Tab] = darkBgColor;							// Darken inactive tabs.
	style.Colors[ImGuiCol_TabHovered] = groupColor;						// Brighten tabs on hover.
	style.Colors[ImGuiCol_TabActive] = bgColor;							// Match the active tab to its window.
	style.Colors[ImGuiCol_TabUnfocused] = darkBgColor;
	style.Colors[ImGuiCol_TabUnfocusedActive] = bgColor;

	// Hierarchy nodes and collapsible Inspector components
	style.Colors[ImGuiCol_Header] = groupColor; 
	style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
	style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);

	// Buttons
	style.Colors[ImGuiCol_Button] = groupColor;
	style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
	style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.40f, 0.40f, 0.40f, 1.00f);

	// Accent color for cursors, check marks and slider handles
	style.Colors[ImGuiCol_CheckMark] = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
	style.Colors[ImGuiCol_SliderGrab] = accentColorHover;
	style.Colors[ImGuiCol_SliderGrabActive] = accentColorActive;
	style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(accentColor.x, accentColor.y, accentColor.z, 0.40f);

	// Draggable separators
	style.Colors[ImGuiCol_Separator] = style.Colors[ImGuiCol_Border];		// Match the border color.
	style.Colors[ImGuiCol_SeparatorHovered] = accentColor;                  // Highlight the resize handle on hover.
	style.Colors[ImGuiCol_SeparatorActive] = accentColorActive;

	// Scrollbars
	style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
	style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
	style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.45f, 0.45f, 0.45f, 1.00f);
	style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.55f, 0.55f, 0.55f, 1.00f);

	// ImGuizmo Style
	ImGuizmo::Style& styleGuizmo = ImGuizmo::GetStyle();

	// Set gizmo line widths and handle sizes.
	styleGuizmo.TranslationLineThickness = 4.0f;   // Use thicker translation axes to match Unity.
	styleGuizmo.TranslationLineArrowSize = 10.0f;  // Translation arrow size
	styleGuizmo.RotationLineThickness = 4.0f;   // Rotation ring thickness
	styleGuizmo.RotationOuterLineThickness = 2.0f;
	styleGuizmo.ScaleLineThickness = 4.0f;
	styleGuizmo.ScaleLineCircleSize = 8.0f;   // Scale handle size

	// Set the size of the central handle.
	styleGuizmo.CenterCircleSize = 5.0f;

	// Size the gizmo in clip space.
	ImGuizmo::SetGizmoSizeClipSpace(0.12f);
}
void Pitaya::Editor::GUI::NewFrame()
{
	BeginFrame();
	SetupDockSpace();
	DrawPanels();
	EndFrame();
}
void Pitaya::Editor::GUI::BeginFrame()
{
	// NewFrame may clear the atlas updates still being read by the render thread.
	drawer.WaitForTextureUpload();
#if defined(PITAYA_WINDOW_GLFW)
	ImGui_ImplGlfw_NewFrame();
#endif
	ImGui::NewFrame(); 
	ImGuizmo::BeginFrame();
}
void Pitaya::Editor::GUI::SetupDockSpace()
{
	static bool fullscreen = true;
	static ImGuiDockNodeFlags dockspaceFlags =
		ImGuiDockNodeFlags_PassthruCentralNode |
		ImGuiDockNodeFlags_NoWindowMenuButton |
		ImGuiDockNodeFlags_NoCloseButton;
	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoBringToFrontOnFocus |
		ImGuiWindowFlags_NoNavFocus |
		ImGuiWindowFlags_MenuBar;

	int styleColorPushCount = 0;
	int styleVarPushCount = 0;
	if (fullscreen)
	{
		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(viewport->WorkPos);
		ImGui::SetNextWindowSize(viewport->WorkSize);
		ImGui::SetNextWindowViewport(viewport->ID);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		styleVarPushCount = 2;
	}
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	styleColorPushCount = 1;
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	styleVarPushCount += 1;

	ImGui::Begin("DockSpace", nullptr, windowFlags);
	ImGui::PopStyleVar(1);
	styleVarPushCount -= 1;
	if (fullscreen && styleVarPushCount > 0)
	{
		ImGui::PopStyleVar(styleVarPushCount);
		styleVarPushCount = 0;
	}

	DrawMenuBar();
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
	DrawToolbar();
	ImGui::PopStyleVar();

	ImGuiIO& io = ImGui::GetIO();
	if (io.ConfigFlags & ImGuiConfigFlags_DockingEnable)
	{
		ImGuiID dockspaceId = ImGui::GetID("DockSpace");
		if (ImGui::DockBuilderGetNode(dockspaceId) == nullptr)
		{
			ImGui::DockBuilderRemoveNode(dockspaceId);
			ImGui::DockBuilderAddNode(dockspaceId, dockspaceFlags | ImGuiDockNodeFlags_DockSpace);
			ImGui::DockBuilderSetNodeSize(dockspaceId, ImGui::GetMainViewport()->WorkSize);
			ImGui::DockBuilderFinish(dockspaceId);
		}
		ImGui::DockSpace(dockspaceId, ImVec2(0.0f, -ImGui::GetFrameHeight()), dockspaceFlags);
	}
	DrawStatusBar();

	if (styleColorPushCount > 0)
	{
		ImGui::PopStyleColor(styleColorPushCount);
		styleColorPushCount = 0;
	}
}
void Pitaya::Editor::GUI::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
        if (ImGui::BeginMenu("File"))
        {
            ImGui::BeginDisabled(Pitaya::Editor::Editor::Instance().GetStateMachine().IsGameplayActive());
            if (ImGui::MenuItem("Open Scene..."))
                RequestSceneFile(false);
            if (ImGui::MenuItem("Save Scene"))
            {
                if (scenePath.empty())
                {
                    RequestSceneFile(true);
                }
                else
                {
                    pendingScene = scenePath;
                    saveRequested = true;
                }
            }
            if (ImGui::MenuItem("Save Scene As..."))
                RequestSceneFile(true);
            ImGui::EndDisabled();
            ImGui::EndMenu();
        }
		if (ImGui::BeginMenu("Panel"))
		{
			for (auto* panel : panels.Each())
			{
				if (ImGui::MenuItem(panel->GetName().data(), nullptr, panel->GetOpenState()))
				{
					panel->Toggle();
				}
			}
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("System"))
		{
#if defined(PITAYA_PLATFORM_WINDOWS)
			static bool isConsoleOpen = (GetConsoleWindow() != nullptr);
			if (ImGui::MenuItem("Console", nullptr, &isConsoleOpen))
			{
				if (isConsoleOpen)
				{
					OpenConsole();
				}
				else
				{
					CloseConsole();
				}
			}
#endif
			if (ImGui::MenuItem("MemoryAnalysis"))
			{
				panels.consolePanel.Console(Pitaya::Log::LogLevel::Debug, Pitaya::Core::ReadMemoryState<eastl::string>());
			}
			if (ImGui::MenuItem("HookState"))
			{
				panels.consolePanel.Console(Pitaya::Log::LogLevel::Debug, HOOK_STATE);
			}
			ImGui::EndMenu();
		}
		ImGui::EndMenuBar();
	}
}
void Pitaya::Editor::GUI::RequestSceneFile(bool save)
{
	const char* filters[] = { "*.scene" };
	auto initial = scenePath;
	if (initial.empty())
	{
		const auto& folder = Pitaya::IO::GetRoot(Pitaya::IO::Directory::Scene);
		if (save && Pitaya::IO::CreateDirectories(folder) != Pitaya::IO::FileResult::Success)
			Pitaya::Log::Warning("Could not create the default scene directory.");
		initial = folder / "Untitled.scene";
	}

	const auto text = initial.u8string();
	const char* name = reinterpret_cast<const char*>(text.c_str());
	const char* chosen = save
		? tinyfd_saveFileDialog("Save Scene As", name, 1, filters, "Pitaya Scene")
		: tinyfd_openFileDialog("Open Scene", name, 1, filters, "Pitaya Scene", 0);
	if (!chosen)
		return;

	std::filesystem::path path(reinterpret_cast<const char8_t*>(chosen));
	if (save && path.extension().empty())
	{
		path += ".scene";
		if (Pitaya::IO::Exists(path) &&
			!tinyfd_messageBox("Replace Scene", "Replace the existing scene file?", "yesno", "warning", 0))
			return;
	}
	if (Pitaya::Core::ToLower(path.extension().string()) != ".scene")
	{
		Pitaya::Log::Warning("Select a Pitaya .scene file.");
		return;
	}
	if (!save && !tinyfd_messageBox("Open Scene", "Discard unsaved changes to the current scene?", "yesno", "warning", 0))
		return;

	pendingScene = std::move(path);
	saveRequested = save;
}
void Pitaya::Editor::GUI::ApplySceneRequest()
{
	// Render items still borrow pointers from the scene while the menu is open.
	// Apply the request before collecting any items for the next frame.
	if (pendingScene.empty())
		return;

	const auto path = std::exchange(pendingScene, std::filesystem::path{});
	if (Pitaya::Editor::Editor::Instance().GetStateMachine().IsGameplayActive())
		return;

	const auto text = path.generic_u8string();
	const auto* filename = reinterpret_cast<const char*>(text.c_str());
	const bool success = saveRequested ? Pitaya::Runtime::SaveScene(path) : Pitaya::Runtime::LoadScene(path);
	if (!success)
	{
		Pitaya::Log::Error("Failed to {} scene {}", saveRequested ? "save" : "open", filename);
		return;
	}

	scenePath = path;
	if (!saveRequested)
		context.Selection = {};
	Pitaya::Log::Info("{} scene {}", saveRequested ? "Saved" : "Opened", filename);
}
void Pitaya::Editor::GUI::DrawToolbar()
{
	ImGuiStyle& style = ImGui::GetStyle();
	ImVec4 toolbarBgColor = style.Colors[ImGuiCol_MenuBarBg];

	ImGui::PushStyleColor(ImGuiCol_ChildBg, toolbarBgColor);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

	const float windowWidth = ImGui::GetContentRegionAvail().x;
	const float buttonSize = ImGui::GetFontSize() + 4.0f;
	const ImVec2 btnSize(buttonSize, buttonSize);
	constexpr float sidePadding = 8.0f;
	constexpr float spacing = 6.0f;
	const float leftEnd = sidePadding + 4.0f * buttonSize + 3.0f * 2.0f;
	const float centerGroupWidth = 3.0f * buttonSize + 2.0f * spacing;
	const float centerX = (windowWidth - centerGroupWidth) * 0.5f;
	const bool wrap = centerX < leftEnd + spacing;
	const float rowHeight = buttonSize + 4.0f;
	const float rightWidth = ImMax(66.0f, ImGui::CalcTextSize(ICON_FA_GLOBE " Global").x + 4.0f);
	const float rightSpace = windowWidth - sidePadding - spacing - (wrap ? leftEnd : centerX + centerGroupWidth);
	const bool iconOnly = rightSpace < rightWidth;
	const float rightBtnWidth = iconOnly ? buttonSize : rightWidth;
	const float rightX = windowWidth - rightBtnWidth - sidePadding;
	const bool extraRow = rightSpace < rightBtnWidth;
	const float toolbarHeight = rowHeight * (extraRow ? 3.0f : wrap ? 2.0f : 1.0f);
	constexpr float centerY = 2.0f;

	ImGui::BeginChild("##EditorToolbar", ImVec2(0, toolbarHeight), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
	ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.0f, 2.0f));
	ImGui::PushStyleColor(ImGuiCol_Border, style.Colors[ImGuiCol_BorderShadow]);
	ImVec4 bgNormal = style.Colors[ImGuiCol_Button];
	ImVec4 bgHover = style.Colors[ImGuiCol_ButtonHovered];
	ImVec4 bgActiveClick = style.Colors[ImGuiCol_ButtonActive];
	ImVec4 toolActiveBg = ImVec4(0.2f, 0.5f, 0.8f, 1.0f);
	ImVec4 toolHoverBg = ImVec4(0.3f, 0.6f, 0.9f, 1.0f);

	// Transform tools on the left
	ImGui::SetCursorPosY(centerY);		// Set each axis separately so SameLine does not shift the buttons vertically.
	ImGui::SetCursorPosX(sidePadding);
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2.0f, 0.0f));

	const char* toolNames[] = {
		ICON_FA_ARROW_POINTER,
		ICON_FA_ARROWS_UP_DOWN_LEFT_RIGHT,
		ICON_FA_ROTATE,
		ICON_FA_EXPAND };
	const char* toolTips[] = { "Select", "Translate", "Rotate", "Scale" };
	TransformTool tools[] = { TransformTool::Select, TransformTool::Translate, TransformTool::Rotate, TransformTool::Scale };

	for (int i = 0; i < 4; ++i)
	{
		bool isToolActive = (context.ToolState.ActiveTool == tools[i]);
		ImGui::PushStyleColor(ImGuiCol_Button, isToolActive ? toolActiveBg : bgNormal);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, isToolActive ? toolHoverBg : bgHover);
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, isToolActive ? toolActiveBg : bgActiveClick);

		if (ImGui::Button(toolNames[i], btnSize)) { context.ToolState.ActiveTool = tools[i]; }
		if (ImGui::IsItemHovered()) { ImGui::SetTooltip("%s", toolTips[i]); }

		ImGui::PopStyleColor(3);
		if (i < 3) { ImGui::SameLine(); } // Keep all four tools on one row.
	}
	ImGui::PopStyleVar();

	// Centered playback controls
	ImGui::SetCursorPosY(wrap ? rowHeight + centerY : centerY);
	ImGui::SetCursorPosX(centerX);
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(spacing, 0.0f));

	auto& stateMachine = Pitaya::Editor::Editor::Instance().GetStateMachine();

	const bool gameplayActive = stateMachine.IsGameplayActive();
	const bool isPaused = stateMachine.IsPaused();
	const bool compiling = !gameplayActive && Pitaya::Editor::Editor::Instance().GetScriptCompiler().IsRefreshing();

	// Play and Stop
	ImGui::BeginDisabled(compiling);
	ImGui::PushStyleColor(ImGuiCol_Button, gameplayActive ? toolActiveBg : bgNormal);
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, gameplayActive ? toolHoverBg : bgHover);
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, gameplayActive ? toolActiveBg : bgActiveClick);

	if (ImGui::Button(gameplayActive ? ICON_FA_STOP : ICON_FA_PLAY, btnSize))
	{
		stateMachine.RequestGameplay(gameplayActive ? Pitaya::Engine::GameplayRequest::Stop : Pitaya::Engine::GameplayRequest::Play);
	}
	if (ImGui::IsItemHovered()) { ImGui::SetTooltip(gameplayActive ? "Stop" : "Play"); }
	ImGui::PopStyleColor(3);
	ImGui::EndDisabled();
	if (compiling && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
		ImGui::SetTooltip("Refreshing scripts...");
	ImGui::SameLine();

	// Disable Pause and Step outside play mode.
	if (!gameplayActive) { ImGui::BeginDisabled(); }

	// Pause and Resume
	ImGui::PushStyleColor(ImGuiCol_Button, isPaused ? toolActiveBg : bgNormal);
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, isPaused ? toolHoverBg : bgHover);
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, isPaused ? toolActiveBg : bgActiveClick);
	if (ImGui::Button(ICON_FA_PAUSE, btnSize))
	{
		stateMachine.RequestGameplay(isPaused ? Pitaya::Engine::GameplayRequest::Resume : Pitaya::Engine::GameplayRequest::Pause);
	}
	if (ImGui::IsItemHovered()) { ImGui::SetTooltip(isPaused ? "Resume" : "Pause"); }
	ImGui::PopStyleColor(3);
	ImGui::SameLine();

	// Step one frame
	ImGui::PushStyleColor(ImGuiCol_Button, bgNormal);
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bgHover);
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, bgActiveClick);
	if (ImGui::Button(ICON_FA_FORWARD_STEP, btnSize))
	{
		// TODO Advance the simulation by one frame.
	}
	if (ImGui::IsItemHovered()) { ImGui::SetTooltip("Step Frame"); }
	ImGui::PopStyleColor(3);

	if (!gameplayActive) { ImGui::EndDisabled(); }

	ImGui::PopStyleVar(); // Restore the spacing after the playback controls.
	const float textEnd = wrap ? windowWidth - sidePadding : rightX - spacing;
	if (compiling && centerX + centerGroupWidth + 10.0f + ImGui::CalcTextSize("Refreshing scripts...").x <= textEnd)
	{
		ImGui::SameLine(0.0f, 10.0f);
		ImGui::TextDisabled("Refreshing scripts...");
	}

	const char* local = iconOnly ? ICON_FA_CUBE : ICON_FA_CUBE " Local";
	const char* global = iconOnly ? ICON_FA_GLOBE : ICON_FA_GLOBE " Global";
	ImGui::SetCursorPosY(extraRow ? rowHeight * 2.0f + centerY : centerY);
	ImGui::SetCursorPosX(rightX);
	if (ImGui::Button(context.ToolState.IsLocal ? local : global, ImVec2(rightBtnWidth, buttonSize))) { context.ToolState.IsLocal = !context.ToolState.IsLocal; }
	if (ImGui::IsItemHovered()) { ImGui::SetTooltip("Toggle Gizmo Coordinate Space"); }
	ImGui::PopStyleColor(); //ImGuiCol_Border
	ImGui::PopStyleVar(3);

	ImGui::EndChild();

	// Draw the bottom separator.
	ImVec2 rectMin = ImGui::GetItemRectMin(); // Top-left corner
	ImVec2 rectMax = ImGui::GetItemRectMax(); // Bottom-right corner
	ImGui::GetWindowDrawList()->AddLine(
		ImVec2(rectMin.x, rectMax.y - 1.0f),
		ImVec2(rectMax.x, rectMax.y - 1.0f),
		ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_Border]),
		1.0f);	// One pixel thick

	ImGui::PopStyleVar();	// Restore the window padding.
	ImGui::PopStyleColor(); // Restore the child background color.
}
void Pitaya::Editor::GUI::DrawStatusBar()
{
	const float height = ImGui::GetFrameHeight();
	const ImVec2 pos = ImGui::GetWindowPos();
	const ImVec2 size = ImGui::GetWindowSize();
	const ImVec2 bottomRight(pos.x + size.x, pos.y + size.y);
	const ImVec2 topLeft(pos.x, bottomRight.y - height);
	auto* drawList = ImGui::GetWindowDrawList();
	drawList->AddRectFilled(topLeft, bottomRight, ImGui::GetColorU32(ImGuiCol_MenuBarBg));
	drawList->AddLine(topLeft, ImVec2(bottomRight.x, topLeft.y), ImGui::GetColorU32(ImGuiCol_Separator));

	const bool compiling = Pitaya::Editor::Editor::Instance().GetScriptCompiler().IsCompiling();
	const float radius = height * 0.33f;
	const ImVec2 center(bottomRight.x - ImGui::GetStyle().WindowPadding.x - radius, topLeft.y + height * 0.5f);
	if (compiling)
	{
		const float angle = static_cast<float>(std::fmod(ImGui::GetTime(), 1.0)) * 2.0f * IM_PI;
		drawList->AddCircle(center, radius, ImGui::GetColorU32(ImGuiCol_Text, 0.2f), 0, 2.0f);
		drawList->PathArcTo(center, radius - 0.5f, angle, angle + 1.4f * IM_PI, 24);
		drawList->PathStroke(ImGui::GetColorU32(ImGuiCol_SliderGrab), ImDrawFlags_None, 2.0f);
	}
	else
	{
		const auto color = ImGui::GetColorU32(ImGuiCol_Text, 0.85f);
		drawList->AddCircle(center, radius, color, 0, 1.5f);
		ImGui::RenderCheckMark(drawList, ImVec2(center.x - radius * 0.5f, center.y - radius * 0.5f), color, radius);
	}

	if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(ImVec2(center.x - height * 0.5f, topLeft.y), bottomRight))
		ImGui::SetTooltip(compiling ? "Compiling scripts..." : "Script compiler idle");
}
void Pitaya::Editor::GUI::DrawPanels()
{
	for (auto* panel : panels.Each())
	{
		panel->Draw();
	}
}
void Pitaya::Editor::GUI::EndFrame()
{
	ImGui::End();
	ImGui::Render();

	// TODO Synchronize detached windows with the render thread before drawing them.
	//if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	//{
	//	ImGui::UpdatePlatformWindows();
	//	ImGui::RenderPlatformWindowsDefault();
	//	glfwMakeContextCurrent(nullptr);
	//}
}

void Pitaya::Editor::GUI::Drawer::Draw(Pitaya::Core::PassKey<Editor>)
{
#if defined(PITAYA_GRAPHICS_OPENGL)
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, buffers[1 - writeIndex].WindowSize.x, buffers[1 - writeIndex].WindowSize.y);
	glClearColor(Pitaya::Core::Color::Dark.r, Pitaya::Core::Color::Dark.g, Pitaya::Core::Color::Dark.b, Pitaya::Core::Color::Dark.a);
	glClearDepth(1.0f);
	glClearStencil(0x00);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplOpenGL3_RenderDrawData(&buffers[1 - writeIndex].DrawData);
#endif
}
