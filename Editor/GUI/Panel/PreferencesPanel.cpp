#include<Editor/GUI/Panel/PreferencesPanel.h>
#include<Editor/Editor.h>
#include<Editor/GUI/ImGui/imgui_internal.h>

#include<cstring>

void Pitaya::Editor::PreferencesPanel::RegisterSettings()
{
    ImGuiSettingsHandler settings;
    settings.TypeName = "Pitaya";
    settings.TypeHash = ImHashStr(settings.TypeName);
    settings.UserData = &Pitaya::Editor::Editor::Instance().GetScriptCompiler();
    settings.ReadOpenFn = [](ImGuiContext*, ImGuiSettingsHandler* handler, const char* section) -> void*
        {
            return std::strcmp(section, "Scripting") == 0 ? handler->UserData : nullptr;
        };
    settings.ReadLineFn = [](ImGuiContext*, ImGuiSettingsHandler*, void* entry, const char* line)
        {
            auto* compiler = static_cast<ScriptCompiler*>(entry);
            if (std::strcmp(line, "AutoCompile=0") == 0)
                compiler->SetAutoCompile(false);
            else if (std::strcmp(line, "AutoCompile=1") == 0)
                compiler->SetAutoCompile(true);
        };
    settings.WriteAllFn = [](ImGuiContext*, ImGuiSettingsHandler* handler, ImGuiTextBuffer* buffer)
        {
            auto* compiler = static_cast<ScriptCompiler*>(handler->UserData);
            buffer->appendf("[Pitaya][Scripting]\nAutoCompile=%d\n\n", compiler->GetAutoCompile() ? 1 : 0);
        };
    ImGui::AddSettingsHandler(&settings);
}

void Pitaya::Editor::PreferencesPanel::DrawScriptingSettingsTab()
{
    auto& editor = Pitaya::Editor::Editor::Instance();
    auto& compiler = editor.GetScriptCompiler();
    bool enabled = compiler.GetAutoCompile();
    ImGui::TextUnformatted("C# Scripts");
    ImGui::Separator();
    ImGui::Spacing();
    const auto& style = ImGui::GetStyle();
    const float width = ImGui::GetFrameHeight() + style.ItemInnerSpacing.x + ImGui::CalcTextSize("Auto Refresh & Compile Scripts").x;
    const bool compact = ImGui::GetContentRegionAvail().x < width;
    if (ImGui::Checkbox(compact ? "Auto Compile###AutoCompile" : "Auto Refresh & Compile Scripts###AutoCompile", &enabled))
    {
        compiler.SetAutoCompile(enabled);
        ImGui::MarkIniSettingsDirty();
    }
    ImGui::TextWrapped("Watch Asset/Script for changes while editing. Compilation is deferred until Stop.");
    ImGui::Spacing();
    const bool refreshing = compiler.IsRefreshing();
    ImGui::BeginDisabled(editor.GetStateMachine().IsGameplayActive() || refreshing);
    if (ImGui::Button(refreshing ? "Refreshing..." : "Compile Scripts"))
        compiler.RequestCompile();
    ImGui::EndDisabled();
    ImGui::TextDisabled("%zu scripts available", editor.GetScriptRegistry().GetScripts().size());
}

void Pitaya::Editor::PreferencesPanel::DrawExternalToolsSettingsTab()
{
    ImGui::TextUnformatted("External Tools");
    ImGui::Separator();
    ImGui::Spacing();

    const char* editors[] = { "Visual Studio", "Visual Studio Code", "Rider" };
    DrawFieldLabel("Script Editor", ImGui::CalcTextSize("Visual Studio Code").x + ImGui::GetFrameHeight() + 2.0f * ImGui::GetStyle().FramePadding.x);
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::Combo("##ScriptEditor", &m_ExternalScriptEditor, editors, IM_ARRAYSIZE(editors));

    ImGui::Spacing();
    auto& editor = Pitaya::Editor::Editor::Instance();
    ImGui::BeginDisabled(editor.GetStateMachine().IsGameplayActive() || editor.GetScriptCompiler().IsRefreshing());
    if (ImGui::Button("Regenerate project files"))
        editor.GetScriptCompiler().RequestProjectFiles();
    ImGui::EndDisabled();
    ImGui::TextWrapped("Open GameLogic.sln in this workspace to edit C# scripts. Regenerating project files does not compile scripts.");
}
