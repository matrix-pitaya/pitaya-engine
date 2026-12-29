#include<Editor/GUI/Panel/ProjectPanel.h>
#include<Editor/Editor.h>
#include<Editor/GUI/Utils/InputText.h>
#include<Editor/GUI/Utils/Layout.h>
#include<Editor/GUI/Utils/ScriptDragDrop.h>
#include<Core/Utils/File.h>
#include<Core/Utils/String.h>

#include<algorithm>
#include<cerrno>
#include<cstdio>
#include<string_view>

namespace
{
    std::string GetPathLabel(const std::filesystem::path& path)
    {
        const auto text = path.generic_u8string();
        return { reinterpret_cast<const char*>(text.data()), text.size() };
    }
    void DrawPathLabel(const std::string& label, ImVec2 pos)
    {
        const auto end = ImGui::GetItemRectMax();
        const auto size = ImGui::CalcTextSize(label.c_str());
        if (pos.x < end.x)
            ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), pos, end, end.x, label.c_str(), label.data() + label.size(), &size);
        if (pos.x + size.x > end.x)
            Pitaya::Editor::ShowItemTooltip(label.c_str());
    }
    const char* GetIcon(bool directory, bool script, bool opened)
    {
        if (directory)
            return opened ? ICON_FA_FOLDER_OPEN : ICON_FA_FOLDER;
        return script ? ICON_FA_FILE_CODE : ICON_FA_FILE;
    }
    ImU32 GetIconColor(bool directory, bool script)
    {
        if (directory)
            return IM_COL32(232, 180, 79, 255);
        return script ? IM_COL32(124, 202, 162, 255) : IM_COL32(177, 177, 177, 255);
    }
    bool IsScriptDirectory(const std::filesystem::path& directory, const std::filesystem::path& workspace)
    {
        const auto relative = directory.lexically_relative(workspace / "Asset" / "Script");
        return !relative.empty() && *relative.begin() != "..";
    }
    bool IsValidScriptName(std::string_view type)
    {
        constexpr std::string_view reserved[] = {
            "abstract", "as", "base", "bool", "break", "byte", "case", "catch", "char", "checked", "class",
            "const", "continue", "decimal", "default", "delegate", "do", "double", "else", "enum", "event",
            "explicit", "extern", "false", "finally", "fixed", "float", "for", "foreach", "goto", "if", "implicit",
            "in", "int", "interface", "internal", "is", "lock", "long", "namespace", "new", "null", "object",
            "operator", "out", "override", "params", "private", "protected", "public", "readonly", "ref", "return",
            "sbyte", "sealed", "short", "sizeof", "stackalloc", "static", "string", "struct", "switch", "this",
            "throw", "true", "try", "typeof", "uint", "ulong", "unchecked", "unsafe", "ushort", "using", "virtual",
            "void", "volatile", "while", "__arglist", "__makeref", "__reftype", "__refvalue", "Start", "Update"
        };
        if (type.empty() || (type.front() >= '0' && type.front() <= '9') ||
            type.find_first_not_of("_abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") != std::string_view::npos ||
            std::ranges::find(reserved, type) != std::end(reserved))
            return false;

#if defined(PITAYA_PLATFORM_WINDOWS)
        const auto device = Pitaya::Core::ToUpper<std::string>(type);
        return device != "CON" && device != "PRN" && device != "AUX" && device != "NUL" &&
            !(device.size() == 4 && (device.starts_with("COM") || device.starts_with("LPT")) && device.back() >= '0' && device.back() <= '9');
#else
        return true;
#endif
    }
}

void Pitaya::Editor::ProjectPanel::OnImGuiRender()
{
    // The workspace is fixed by the launch arguments.
    if (workspace.empty())
    {
        workspace = Pitaya::Core::GetWorkspace();
        if (workspace.empty())
        {
            ImGui::TextDisabled("No workspace loaded.");
            return;
        }

        assetRoot.path = workspace / "Asset";
        assetRoot.name = "Asset";
        assetRoot.isDirectory = true;
        SetDirectory(assetRoot.path);
    }

    bool create = false;
    const bool treeMode = ImGui::GetContentRegionAvail().x < 350.0f;
    if (ImGui::BeginChild(treeMode ? "FolderTreeMode" : "GridContentMode"))
    {
        if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            selectedPath = currentDirectory;

        if (treeMode)
        {
            DrawDirectoryTree(assetRoot);
        }
        else
        {
            DrawDirectoryContents();
        }

        revealScript = false;
        create = DrawScriptMenu();
    }
    ImGui::EndChild();

    // Keep the modal ID stable when resizing switches between the tree and grid.
    DrawCreateScriptDialog(create);
}

void Pitaya::Editor::ProjectPanel::SetDirectory(const std::filesystem::path& directory)
{
    currentDirectory = directory;
    selectedPath = directory;
    directoryLabel = GetPathLabel(directory.lexically_relative(workspace));
}

void Pitaya::Editor::ProjectPanel::DrawDirectoryTree(const FileNode& node)
{
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (selectedPath == node.path)
        flags |= ImGuiTreeNodeFlags_Selected;
    if (!node.isDirectory)
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    if (&node == &assetRoot)
        flags |= ImGuiTreeNodeFlags_DefaultOpen;

    if (revealScript && node.isDirectory)
    {
        const auto relative = selectedPath.lexically_relative(node.path);
        if (!relative.empty() && *relative.begin() != "..")
            ImGui::SetNextItemOpen(true);
    }

    // Draw the icon separately so the whole row remains one selectable drag source.
    const auto start = ImGui::GetCursorScreenPos();
    const bool opened = ImGui::TreeNodeEx(node.name.c_str(), flags, " ");
    if (ImGui::IsItemVisible())
    {
        const float iconX = start.x + ImGui::GetTreeNodeToLabelSpacing();
        auto* drawList = ImGui::GetWindowDrawList();
        drawList->AddText(ImVec2(iconX, start.y), GetIconColor(node.isDirectory, node.isScript), GetIcon(node.isDirectory, node.isScript, opened));
        DrawPathLabel(node.name, ImVec2(iconX + ImGui::GetFontSize() + ImGui::GetStyle().ItemInnerSpacing.x, start.y));
    }

    if (ImGui::IsItemClicked() || ImGui::IsItemClicked(ImGuiMouseButton_Right))
    {
        if (node.isDirectory)
        {
            SetDirectory(node.path);
        }
        else
        {
            selectedPath = node.path;
        }
    }
    if (node.isScript)
        ScriptDragDrop::Source(Editor::Instance().GetScriptRegistry(), node.path);
    if (revealScript && selectedPath == node.path)
        ImGui::SetScrollHereY();

    if (node.isDirectory && opened)
    {
        for (const auto& child : GetCachedDirectoryNodes(node.path))
            DrawDirectoryTree(child);
        ImGui::TreePop();
    }
}

void Pitaya::Editor::ProjectPanel::DrawDirectoryContents()
{
    ImGui::BeginDisabled(currentDirectory == assetRoot.path);
    if (ImGui::Button(ICON_FA_ARROW_LEFT "  Back"))
        SetDirectory(currentDirectory.parent_path());
    ImGui::EndDisabled();
    ImGui::SameLine();
    const ImVec2 pathPos = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight()));
    DrawPathLabel(directoryLabel, ImVec2(pathPos.x, pathPos.y + ImGui::GetStyle().FramePadding.y));
    ImGui::Separator();

    const float iconSize = ImGui::GetFontSize() * 2.5f;
    const int columns = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / (iconSize * 2.2f)));
    if (!ImGui::BeginTable("ContentGrid", columns))
        return;

    ImGui::PushID(directoryLabel.c_str());
    for (const auto& node : GetCachedDirectoryNodes(currentDirectory))
    {
        ImGui::TableNextColumn();
        ImGui::PushID(node.name.c_str());
        const float width = ImGui::GetContentRegionAvail().x;
        const auto start = ImGui::GetCursorScreenPos();
        const auto label = ImGui::CalcTextSize(node.name.c_str(), nullptr, false, width);
        const ImVec2 size(width, iconSize + 12.0f + label.y);
        const bool clicked = ImGui::Selectable("##Asset", selectedPath == node.path, ImGuiSelectableFlags_None, size);
        if (clicked && node.isDirectory)
        {
            SetDirectory(node.path);
        }
        else if (clicked || ImGui::IsItemClicked(ImGuiMouseButton_Right))
        {
            selectedPath = node.path;
        }

        if (node.isScript)
            ScriptDragDrop::Source(Editor::Instance().GetScriptRegistry(), node.path);

        if (revealScript && selectedPath == node.path)
            ImGui::SetScrollHereY();

        if (!ImGui::IsItemVisible())
        {
            ImGui::PopID();
            continue;
        }

        auto* drawList = ImGui::GetWindowDrawList();
        const char* icon = GetIcon(node.isDirectory, node.isScript, false);
        ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 2.5f);
        const float iconX = start.x + (width - ImGui::CalcTextSize(icon).x) * 0.5f;
        drawList->AddText(ImVec2(iconX, start.y + 5.0f), GetIconColor(node.isDirectory, node.isScript), icon);
        ImGui::PopFont();
        const ImVec2 textPos(start.x + (width - label.x) * 0.5f, start.y + iconSize + 9.0f);
        drawList->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ImGui::GetColorU32(ImGuiCol_Text),
            node.name.c_str(), nullptr, width);
        ImGui::PopID();
    }
    ImGui::PopID();
    ImGui::EndTable();
}

const eastl::vector<Pitaya::Editor::ProjectPanel::FileNode>& Pitaya::Editor::ProjectPanel::GetCachedDirectoryNodes(const std::filesystem::path& directory)
{
    auto& cache = directoryCache[directory];
    const double now = ImGui::GetTime();
    if (now < cache.nextCheckTime)
        return cache.nodes;

    cache.nextCheckTime = now + 0.5;
    std::error_code error;
    const auto modified = std::filesystem::last_write_time(directory, error);
    if (error)
    {
        cache.nodes.clear();
        cache.lastWriteTime = {};
        return cache.nodes;
    }
    if (modified == cache.lastWriteTime)
        return cache.nodes;

    cache.nodes.clear();
    std::filesystem::directory_iterator it(directory, error);
    for (; !error && it != std::filesystem::directory_iterator(); it.increment(error))
    {
        const bool isDirectory = it->is_directory(error);
        if (error)
            break;

        auto& node = cache.nodes.emplace_back();
        node.path = it->path();
        node.name = GetPathLabel(node.path.filename());
        node.isDirectory = isDirectory;
        node.isScript = !isDirectory && node.name.size() > 3 && ImStricmp(node.name.c_str() + node.name.size() - 3, ".cs") == 0;
    }

    std::sort(cache.nodes.begin(), cache.nodes.end(), [](const FileNode& a, const FileNode& b)
        {
            return a.isDirectory != b.isDirectory ? a.isDirectory : a.name < b.name;
        });
    if (!error)
        cache.lastWriteTime = modified;
    return cache.nodes;
}

bool Pitaya::Editor::ProjectPanel::DrawScriptMenu()
{
    ContextMenuStyle style;
    if (!ImGui::BeginPopupContextWindow("ProjectMenu"))
        return false;

    auto& editor = Pitaya::Editor::Editor::Instance();
    auto& compiler = editor.GetScriptCompiler();
    const bool create = ImGui::MenuItemEx("Create C# Script", ICON_FA_FILE_CODE);
    if (ImGui::MenuItemEx("Compile Scripts", ICON_FA_GEARS, nullptr, false,
        !compiler.IsRefreshing() && !editor.GetStateMachine().IsGameplayActive()))
        compiler.RequestCompile();
    ImGui::EndPopup();
    return create;
}

void Pitaya::Editor::ProjectPanel::DrawCreateScriptDialog(bool create)
{
    if (!create && !ImGui::IsPopupOpen("Create C# Script"))
        return;
    if (create)
    {
        std::error_code error;
        scriptDirectory = std::filesystem::is_directory(selectedPath, error) ? selectedPath : selectedPath.parent_path();
        if (!IsScriptDirectory(scriptDirectory, workspace))
            scriptDirectory = workspace / "Asset" / "Script";

        scriptDirectoryLabel = GetPathLabel(scriptDirectory.lexically_relative(workspace));
        scriptName.clear();
        scriptError = nullptr;
        ImGui::OpenPopup("Create C# Script");
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));
    const auto* viewport = ImGui::GetMainViewport();
    const float width = std::clamp(viewport->WorkSize.x - 16.0f, 1.0f, ImGui::GetFontSize() * 20.0f + 24.0f);
    ImGui::SetNextWindowPos(viewport->GetWorkCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(width, 0));
    if (ImGui::BeginPopupModal("Create C# Script", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove))
    {
        auto& editor = Pitaya::Editor::Editor::Instance();
        auto& compiler = editor.GetScriptCompiler();
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("%s", scriptDirectoryLabel.c_str());
        ImGui::Spacing();
        if (ImGui::IsWindowAppearing())
            ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(-1.0f);
        const bool enter = InputText("##ScriptName", scriptName, "Class name", ImGuiInputTextFlags_EnterReturnsTrue);
        if (ImGui::IsItemEdited())
            scriptError = nullptr;

        if (!compiler.GetAutoCompile())
            ImGui::TextDisabled("Run Compile Scripts to add this class to the Inspector.");
        ImGui::Spacing();
        if (ImGui::Button("Create") || enter)
        {
            scriptError = CreateScript();
            if (!scriptError)
            {
                if (compiler.GetAutoCompile() && !editor.GetStateMachine().IsGameplayActive())
                    compiler.RequestCompile();
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape))
            ImGui::CloseCurrentPopup();
        if (scriptError)
            ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.35f, 1.0f), "%s", scriptError);
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

const char* Pitaya::Editor::ProjectPanel::CreateScript()
{
    if (!IsValidScriptName(scriptName.c_str()))
        return "Use a valid, non-reserved class name (A-Z, a-z, 0-9, _).";

    std::error_code error;
    auto directory = std::filesystem::canonical(workspace, error);
    if (error || !IsScriptDirectory(scriptDirectory, workspace))
        return "Choose a folder inside Asset/Script.";

    // Check each folder before descending so a junction cannot redirect script creation.
    for (const auto& folder : scriptDirectory.lexically_relative(workspace))
    {
        if (folder == "..")
            return "Choose a folder inside Asset/Script.";
        directory /= folder;
        std::filesystem::create_directory(directory, error);
        if (error || std::filesystem::canonical(directory, error) != directory)
            return "Cannot create scripts in this folder.";
    }

    const auto path = scriptDirectory / (std::string(scriptName.c_str()) + ".cs");
    // Exclusive creation keeps existing scripts intact even if another editor saves first.
#if defined(PITAYA_PLATFORM_WINDOWS)
    std::FILE* file = nullptr;
    const auto result = _wfopen_s(&file, path.c_str(), L"wbx");
    if (result)
        return result == EEXIST ? "This file already exists." : "Cannot create the script file.";
#else
    std::FILE* file = std::fopen(path.c_str(), "wbx");
    if (!file)
        return errno == EEXIST ? "This file already exists." : "Cannot create the script file.";
#endif

    const int written = std::fprintf(file,
        "using Pitaya;\n"
        "using Pitaya.Core;\n\n"
        "namespace Game\n"
        "{\n"
        "    public sealed class %s : global::Pitaya.Behaviour\n"
        "    {\n"
        "        public void Start()\n"
        "        {\n"
        "        }\n\n"
        "        public void Update()\n"
        "        {\n"
        "        }\n"
        "    }\n"
        "}\n", scriptName.c_str());
    if (std::fclose(file) != 0 || written < 0)
    {
        std::filesystem::remove(path, error);
        return "Failed to write the script file.";
    }

    SetDirectory(scriptDirectory);
    selectedPath = path;
    revealScript = true;
    directoryCache.clear();
    return nullptr;
}
