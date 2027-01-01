#pragma once

#include<Editor/GUI/Panel/ViewportPanel.h>
#include<Editor/GUI/IconFontCppHeaders/IconsFontAwesome6.h>
#include<Editor/GUI/ImGui/ImGuizmo/ImGuizmo.h>
#include<Editor/Common/TransformTool.h>
#include<eastl/string_view.h>
#include<entt/entt.hpp>

namespace Pitaya::Editor
{
    class SceneViewportPanel final : public ViewportPanel
    {
        friend class GUI;
    private:
        explicit SceneViewportPanel(eastl::string_view name = "Scene")
            : ViewportPanel(name) { }
        ~SceneViewportPanel() override = default;

    public:
        SceneViewportPanel(const SceneViewportPanel&) = delete;
        SceneViewportPanel& operator=(const SceneViewportPanel&) = delete;
        SceneViewportPanel(SceneViewportPanel&&) = delete;
        SceneViewportPanel& operator=(SceneViewportPanel&&) = delete;

    private:
        void OnImGuiRender() override
        {
            DrawMenuBar();
            ViewportPanel::OnImGuiRender();
            if (viewportSize.x > 0.0f && viewportSize.y > 0.0f)
            {
                AcceptAssets();
                ImGui::PushClipRect(viewportBoundsMin, ImVec2(viewportBoundsMin.x + viewportSize.x, viewportBoundsMin.y + viewportSize.y), true);
                DrawGizmos();
                ImGui::PopClipRect();
            }
        }
        ImGuiWindowFlags GetWindowFlags() override
        {
            return ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_MenuBar;
        }

    private:
		void DrawMenuBar();
        void DrawGizmos();
        void AcceptAssets();
    };
}
