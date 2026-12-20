#include<Editor/GUI/Panel/ProjectPanel.h>
#include<Editor/Editor.h>
#include<Core/Utils/String.h>

#include<cerrno>
#include<cstdio>
#include<string_view>

namespace
{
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
        if (type.empty() || type.size() + sizeof("Game.") > Pitaya::Runtime::Script::MAX_STR_SIZE ||
            (type.front() >= '0' && type.front() <= '9') ||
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

void Pitaya::Editor::ProjectPanel::DrawScriptMenu()
{
    auto& editor = Pitaya::Editor::Editor::Instance();
    auto& compiler = editor.GetScriptCompiler();
    bool create = false;
    if (ImGui::BeginPopupContextWindow("ProjectMenu"))
    {
        if (ImGui::BeginMenu("Create"))
        {
            create = ImGui::MenuItem(ICON_FA_FILE_CODE " C# Script");
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Compile Scripts", nullptr, false, !compiler.IsRefreshing() && !editor.GetStateMachine().IsGameplayActive()))
            compiler.RequestCompile();
        ImGui::EndPopup();
    }
    if (create)
    {
        std::error_code error;
        scriptDirectory = std::filesystem::is_directory(selectedPath, error) ? selectedPath : selectedPath.parent_path();
        if (!IsScriptDirectory(scriptDirectory, baseDirectory))
            scriptDirectory = baseDirectory / "Asset" / "Script";

        scriptName[0] = '\0';
        scriptError = nullptr;
        ImGui::OpenPopup("Create C# Script");
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));
    if (ImGui::BeginPopupModal("Create C# Script", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextDisabled("%s", scriptDirectory.lexically_relative(baseDirectory).generic_string().c_str());
        ImGui::Spacing();
        if (ImGui::IsWindowAppearing())
            ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(320.0f);
        const bool enter = ImGui::InputTextWithHint("##ScriptName", "Class name", scriptName.data(), scriptName.size(), ImGuiInputTextFlags_EnterReturnsTrue);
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
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

const char* Pitaya::Editor::ProjectPanel::CreateScript()
{
    if (!IsValidScriptName(scriptName.data()))
        return "Use a valid, non-reserved class name (A-Z, a-z, 0-9, _).";

    std::error_code error;
    auto directory = std::filesystem::canonical(baseDirectory, error);
    if (error || !IsScriptDirectory(scriptDirectory, baseDirectory))
        return "Choose a folder inside Asset/Script.";

    // Check each folder before descending so a junction cannot redirect script creation.
    for (const auto& folder : scriptDirectory.lexically_relative(baseDirectory))
    {
        if (folder == "..")
            return "Choose a folder inside Asset/Script.";
        directory /= folder;
        std::filesystem::create_directory(directory, error);
        if (error || std::filesystem::canonical(directory, error) != directory)
            return "Cannot create scripts in this folder.";
    }

    const auto path = scriptDirectory / (std::string(scriptName.data()) + ".cs");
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
        "}\n", scriptName.data());
    if (std::fclose(file) != 0 || written < 0)
    {
        std::filesystem::remove(path, error);
        return "Failed to write the script file.";
    }

    currentDirectory = scriptDirectory;
    selectedPath = path;
    revealScript = true;
    directoryCache.clear();
    return nullptr;
}
