#include<Editor/GUI/Panel/ProjectPanel.h>
#include<Editor/Editor.h>
#include<Editor/GUI/Utils/InputText.h>
#include<Editor/GUI/Utils/Layout.h>
#include<Editor/GUI/Utils/ScriptDragDrop.h>
#include<Asset/Common/MaterialData.h>
#include<IO/Common/FuncTable.h>
#include<Core/Utils/Path.h>
#include<Core/Utils/String.h>
#include<Log/Common/FuncTable.h>

#include<algorithm>
#include<string>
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
    bool IsScriptDirectory(const std::filesystem::path& directory)
    {
        const auto relative = directory.lexically_relative(Pitaya::IO::GetRoot(Pitaya::IO::Directory::Script));
        return !relative.empty() && *relative.begin() != "..";
    }
    bool IsValidScriptName(std::string_view type)
    {
        constexpr std::string_view reserved[] =
        {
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

void Pitaya::Editor::ProjectPanel::ProcessFileChanges(std::span<const Pitaya::IO::FileChange> changes)
{
    if (directoryCache.empty())
        return;

    const auto invalidate = [&](const std::filesystem::path& directory)
    {
        const auto found = directoryCache.find(directory);
        if (found == directoryCache.end())
            return;

        found->second.nextCheckTime = 0.0;
        found->second.lastWriteTime = {};
    };
    for (const auto& change : changes)
    {
        if (change.Type == Pitaya::IO::FileChangeType::Rescan)
        {
            directoryCache.clear();
            return;
        }

        invalidate(change.Path.parent_path());
        invalidate(change.Path);
        if (!change.Previous.empty())
        {
            invalidate(change.Previous.parent_path());
            invalidate(change.Previous);
        }
    }
}

void Pitaya::Editor::ProjectPanel::OnImGuiRender()
{
    // The workspace is fixed by the launch arguments.
    if (workspace.empty())
    {
        workspace = Pitaya::IO::GetRoot(Pitaya::IO::Directory::Workspace);
        if (workspace.empty())
        {
            ImGui::TextDisabled("No workspace loaded.");
            return;
        }

        assetRoot.path = Pitaya::IO::GetRoot(Pitaya::IO::Directory::Asset);
        assetRoot.name = "Asset";
        assetRoot.isDirectory = true;
        SetDirectory(assetRoot.path);
    }

    bool create = false;
    const bool treeMode = ImGui::GetContentRegionAvail().x < 350.0f;
    if (ImGui::BeginChild(treeMode ? "FolderTreeMode" : "GridContentMode"))
    {
        if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
        {
            selectedPath = currentDirectory;
            selectedKind = AssetDragDrop::Kind::None;
        }

        if (treeMode)
        {
            DrawDirectoryTree(assetRoot);
        }
        else
        {
            DrawDirectoryContents();
        }

        revealSelection = false;
        create = DrawProjectMenu();
    }
    ImGui::EndChild();

    // Keep the modal ID stable when resizing switches between the tree and grid.
    DrawCreateScriptDialog(create);
}

void Pitaya::Editor::ProjectPanel::SetDirectory(const std::filesystem::path& directory)
{
    currentDirectory = directory;
    selectedPath = directory;
    selectedKind = AssetDragDrop::Kind::None;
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

    if (revealSelection && node.isDirectory)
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
            selectedKind = node.kind;
        }
    }
    // Wait for a click release so dragging a material keeps the entity inspector open.
    if (node.kind == AssetDragDrop::Kind::Material && ImGui::IsItemHovered() &&
        ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !ImGui::GetDragDropPayload() && selectedPath == node.path)
        InspectMaterial();
    if (node.isScript)
        ScriptDragDrop::Source(Editor::Instance().GetScriptRegistry(), node.path);
    else
        AssetDragDrop::Source(node.kind, node.path, node.name.c_str());
    if (revealSelection && selectedPath == node.path)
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
            selectedKind = node.kind;
            if (clicked && node.kind == AssetDragDrop::Kind::Material && !ImGui::GetDragDropPayload())
                InspectMaterial();
        }

        if (node.isScript)
            ScriptDragDrop::Source(Editor::Instance().GetScriptRegistry(), node.path);
        else
            AssetDragDrop::Source(node.kind, node.path, node.name.c_str());

        if (revealSelection && selectedPath == node.path)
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
    std::filesystem::file_time_type modified;
    if (Pitaya::IO::GetLastWriteTime(directory, modified) != Pitaya::IO::FileResult::Success)
    {
        cache.nodes.clear();
        cache.lastWriteTime = {};
        return cache.nodes;
    }
    if (modified == cache.lastWriteTime)
        return cache.nodes;

    cache.nodes.clear();
    const auto relative = directory.lexically_relative(Pitaya::IO::GetRoot(Pitaya::IO::Directory::Project));
    const bool isResource = !relative.empty() && *relative.begin() != "..";
    const auto result = Pitaya::IO::EnumerateDirectory(directory, false, [&](const std::filesystem::directory_entry& entry)
    {
        std::error_code error;
        const bool isDirectory = entry.is_directory(error);
        if (error)
            return false;

        auto label = GetPathLabel(entry.path().filename());
        const auto kind = isDirectory ? AssetDragDrop::Kind::None : AssetDragDrop::Classify(label);
        if (kind == AssetDragDrop::Kind::Metadata || (!isDirectory && label.starts_with(".pitaya-") && label.ends_with(".tmp")))
            return true;

        auto& node = cache.nodes.emplace_back();
        node.path = entry.path();
        node.name = std::move(label);
        node.kind = isResource ? kind : AssetDragDrop::Kind::None;
        node.isDirectory = isDirectory;
        node.isScript = !isDirectory && node.name.size() > 3 && ImStricmp(node.name.c_str() + node.name.size() - 3, ".cs") == 0;
        return true;
    });

    std::sort(cache.nodes.begin(), cache.nodes.end(), [](const FileNode& a, const FileNode& b)
        {
            return a.isDirectory != b.isDirectory ? a.isDirectory : a.name < b.name;
        });
    if (result == Pitaya::IO::FileResult::Success)
        cache.lastWriteTime = modified;
    return cache.nodes;
}

bool Pitaya::Editor::ProjectPanel::DrawProjectMenu()
{
    ContextMenuStyle style;
    if (!ImGui::BeginPopupContextWindow("ProjectMenu"))
        return false;

    auto& editor = Pitaya::Editor::Editor::Instance();
    auto& compiler = editor.GetScriptCompiler();
    if (selectedKind != AssetDragDrop::Kind::None)
    {
        if (ImGui::MenuItemEx("Reimport", ICON_FA_ARROWS_ROTATE))
            Reimport();
        ImGui::Separator();
    }
    if (ImGui::MenuItemEx("Create Material", ICON_FA_PAINT_ROLLER))
        CreateMaterial();
    const bool create = ImGui::MenuItemEx("Create C# Script", ICON_FA_FILE_CODE);
    if (ImGui::MenuItemEx("Compile Scripts", ICON_FA_GEARS, nullptr, false,
        !compiler.IsRefreshing() && !editor.GetStateMachine().IsGameplayActive()))
        compiler.RequestCompile();
    ImGui::EndPopup();
    return create;
}

void Pitaya::Editor::ProjectPanel::InspectMaterial()
{
    std::filesystem::path path;
    Pitaya::Core::GUID id;
    if (!Pitaya::Asset::RegisterAssetFile(selectedPath, {}, path, id))
    {
        Pitaya::Log::Error("Cannot register material {}.", GetPathLabel(selectedPath));
        return;
    }

    auto& selection = Editor::Instance().GetGUI().GetContext().Selection;
    selection.SelectedEntity = entt::null;
    selection.SelectedMaterial = id;
    selection.Type = GUI::Context::Selection::Type::File;
}
void Pitaya::Editor::ProjectPanel::CreateMaterial()
{
    const auto& root = Pitaya::IO::GetRoot(Pitaya::IO::Directory::Project);
    auto directory = Pitaya::IO::IsDirectory(selectedPath) ? selectedPath : selectedPath.parent_path();
    if (!Pitaya::Core::IsSubPath(directory, root))
        directory = root;

    std::string text;
    if (!Pitaya::Asset::MaterialData().SerializeToString(text) ||
        Pitaya::IO::CreateDirectories(directory) != Pitaya::IO::FileResult::Success)
    {
        Pitaya::Log::Error("Cannot create a material in {}.", GetPathLabel(directory));
        return;
    }
    auto path = directory / "New Material.mat";
    for (size_t index = 1; ; ++index)
    {
        const auto result = Pitaya::IO::WriteText(path, text, Pitaya::IO::FileWriteMode::CreateNew);
        if (result == Pitaya::IO::FileResult::Success)
            break;
        if (result != Pitaya::IO::FileResult::AlreadyExists)
        {
            Pitaya::Log::Error("Failed to write {}.", GetPathLabel(path));
            return;
        }
        path = directory / ("New Material " + std::to_string(index) + ".mat");
    }
    directoryCache.erase(directory);
    SetDirectory(directory);
    selectedPath = path;
    selectedKind = AssetDragDrop::Kind::Material;
    revealSelection = true;
    InspectMaterial();
}
void Pitaya::Editor::ProjectPanel::Reimport()
{
    std::filesystem::path path;
    Pitaya::Core::GUID id;
    if (!Pitaya::Asset::RegisterAssetFile(selectedPath, {}, path, id))
    {
        Pitaya::Log::Error("Cannot register {}. Check the source file and its metadata.", GetPathLabel(selectedPath));
        return;
    }

    bool scheduled = Pitaya::Asset::ReloadAsset(id);
    if (!scheduled)
    {
        // A cold source has no cache entry to reload. Start its first import.
        switch (selectedKind)
        {
        case AssetDragDrop::Kind::Mesh:         scheduled = Pitaya::Asset::LoadAsset<Pitaya::Asset::Mesh>(id) != nullptr; break;
        case AssetDragDrop::Kind::Material:     scheduled = Pitaya::Asset::LoadAsset<Pitaya::Asset::Material>(id) != nullptr; break;
        case AssetDragDrop::Kind::RenderTarget: scheduled = Pitaya::Asset::LoadAsset<Pitaya::Asset::RenderTarget>(id) != nullptr; break;
        case AssetDragDrop::Kind::Shader:       scheduled = Pitaya::Asset::LoadAsset<Pitaya::Asset::Shader>(id) != nullptr; break;
        case AssetDragDrop::Kind::HDR:          scheduled = Pitaya::Asset::LoadAsset<Pitaya::Asset::SkyBox>(id) != nullptr; break;
        case AssetDragDrop::Kind::Texture:      scheduled = Pitaya::Asset::LoadAsset<Pitaya::Asset::Texture>(id) != nullptr; break;
        case AssetDragDrop::Kind::Dependency:
            Pitaya::Log::Warning("No loaded model references {}. Reimport the model file first.", GetPathLabel(path));
            return;
        default: return;
        }
    }
    if (scheduled)
        Pitaya::Log::Info("Queued reimport of {}", GetPathLabel(path));
    else
        Pitaya::Log::Error("Cannot queue reimport of {}", GetPathLabel(path));
}

void Pitaya::Editor::ProjectPanel::DrawCreateScriptDialog(bool create)
{
    if (!create && !ImGui::IsPopupOpen("Create C# Script"))
        return;
    if (create)
    {
        scriptDirectory = Pitaya::IO::IsDirectory(selectedPath) ? selectedPath : selectedPath.parent_path();
        if (!IsScriptDirectory(scriptDirectory))
            scriptDirectory = Pitaya::IO::GetRoot(Pitaya::IO::Directory::Script);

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

    auto directory = workspace;
    if (!IsScriptDirectory(scriptDirectory))
        return "Choose a folder inside Asset/Script.";

    // Check each folder before descending so a junction cannot redirect script creation.
    for (const auto& folder : scriptDirectory.lexically_relative(workspace))
    {
        if (folder == "..")
            return "Choose a folder inside Asset/Script.";
        directory /= folder;
        if (Pitaya::IO::CreateDirectories(directory) != Pitaya::IO::FileResult::Success ||
            Pitaya::Core::NormalizePath(directory) != directory)
            return "Cannot create scripts in this folder.";
    }

    const auto path = scriptDirectory / (std::string(scriptName.c_str()) + ".cs");
    std::string source =
        "using Pitaya;\n"
        "using Pitaya.Core;\n\n"
        "namespace Game\n"
        "{\n"
        "    public sealed class ";
    source += scriptName.c_str();
    source += " : global::Pitaya.Behaviour\n"
        "    {\n"
        "        public void Start()\n"
        "        {\n"
        "        }\n\n"
        "        public void Update()\n"
        "        {\n"
        "        }\n"
        "    }\n"
        "}\n";

    const auto result = Pitaya::IO::WriteText(path, source, Pitaya::IO::FileWriteMode::CreateNew);
    if (result == Pitaya::IO::FileResult::AlreadyExists)
        return "This file already exists.";
    if (result != Pitaya::IO::FileResult::Success)
        return "Failed to write the script file.";

    SetDirectory(scriptDirectory);
    selectedPath = path;
    revealSelection = true;
    directoryCache.clear();
    return nullptr;
}
