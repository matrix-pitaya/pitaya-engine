#pragma once

#include<Editor/GUI/Panel/Panel.h>
#include<Editor/GUI/Utils/Layout.h>

#include<eastl/string_view.h>
#include<array>

namespace Pitaya::Editor
{
    class PreferencesPanel final : public Panel
    {
        friend class Pitaya::Editor::GUI;
    private:
        enum class SettingsTab : uint32_t
        {
            General,
            Scripting,
            ExternalTools,
            Theme,
            Physics
        };

    private:
        explicit PreferencesPanel(eastl::string_view name = "Preferences")
            : Panel(name) {}
        ~PreferencesPanel() override = default;

    public:
        PreferencesPanel(const PreferencesPanel&) = delete;
        PreferencesPanel& operator=(const PreferencesPanel&) = delete;
        PreferencesPanel(PreferencesPanel&&) = delete;
        PreferencesPanel& operator=(PreferencesPanel&&) = delete;

    private:
        void OnImGuiRender() override
        {
            constexpr const char* tabs[] = { "General", "Scripting", "External Tools", "Theme & Colors", "Physics" };
            DrawSettingsLayout("PreferencesSplit", tabs, selectedTab, [this]
                {
                    switch (selectedTab)
                    {
                        case SettingsTab::General:       DrawGeneralSettingsTab(); break;
                        case SettingsTab::Scripting:     DrawScriptingSettingsTab(); break;
                        case SettingsTab::ExternalTools: DrawExternalToolsSettingsTab(); break;
                        case SettingsTab::Theme:         DrawThemeSettingsTab(); break;
                        case SettingsTab::Physics:       DrawPhysicsSettingsTab(); break;
                    }
                });
        }
        ImGuiWindowFlags GetWindowFlags() override
        {
            return ImGuiWindowFlags_NoCollapse;
        }

    private:
        void RegisterSettings();
        void DrawScriptingSettingsTab();
        inline void DrawGeneralSettingsTab()
        {
            ImGui::TextUnformatted("General Settings");
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::Checkbox("Enable Auto Save", &m_AutoSave);

            ImGui::BeginDisabled(!m_AutoSave);
            DrawFieldLabel("Auto Save Interval (Mins)", ImGui::GetFontSize() * 7.0f);
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::SliderInt("##AutoSaveInterval", &m_AutoSaveInterval, 1, 60);
            ImGui::EndDisabled();

            ImGui::Spacing();
            if (ImGui::Button("Reset Defaults")) 
            {
                m_AutoSave = true;
                m_AutoSaveInterval = 5;
            }
        }
        void DrawExternalToolsSettingsTab();
        inline void DrawThemeSettingsTab()
        {
            ImGui::TextUnformatted("Editor Theme");
            ImGui::Separator();
            ImGui::Spacing();

            const char* themes[] = { "Dark" };
            DrawFieldLabel("Theme", ImGui::GetFontSize() * 6.0f);
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::Combo("##Theme", &m_CurrentTheme, themes, IM_ARRAYSIZE(themes)))
            {
                if (m_CurrentTheme == 0) { ImGui::StyleColorsDark(); }
                if (m_CurrentTheme == 1) { ImGui::StyleColorsLight(); }
            }
        }
        inline void DrawPhysicsSettingsTab()
        {
            ImGui::TextUnformatted("Physics");
            ImGui::Separator();
            ImGui::Spacing();

            DrawFieldLabel("Gravity", ImGui::GetFontSize() * 10.0f);
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::DragFloat3("##Gravity", m_DefaultGravity.data(), 0.1f);
        }

    private:
        SettingsTab selectedTab = SettingsTab::General;

        // Placeholder settings to load from the configuration system.
        bool  m_AutoSave = true;
        int   m_AutoSaveInterval = 5; // Minutes
        int   m_CurrentTheme = 0;     // 0: Dark, 1: Light
        int   m_ExternalScriptEditor = 0; // 0: VS, 1: VS Code, 2: Rider
        std::array<float, 3> m_DefaultGravity = { 0.0f, -9.81f, 0.0f };
    };
}
