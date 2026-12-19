#pragma once

#include<Editor/GUI/Panel/Panel.h>
#include<Core/Asset/AssetRef.h>
#include<Asset/Common/RenderTarget.h>
#include<Asset/Common/FuncTable.h>
#include<eastl/string_view.h>

namespace Pitaya::Editor
{
    class ViewportPanel : public Panel
    {
        friend class Pitaya::Editor::GUI;
    protected:
        explicit ViewportPanel(eastl::string_view name = "Viewport")
            : Panel(name) { }
        ~ViewportPanel() override = default;

    public:
        ViewportPanel(const ViewportPanel&) = delete;
        ViewportPanel& operator=(const ViewportPanel&) = delete;
        ViewportPanel(ViewportPanel&&) = delete;
        ViewportPanel& operator=(ViewportPanel&&) = delete;

    protected:
        void OnImGuiRender() override
        {
            ImVec2 availSize = ImGui::GetContentRegionAvail();
            if (availSize.x <= 0 || availSize.y <= 0) { return; }

            ImVec2 renderSize;
            float windowAspect = availSize.x / availSize.y;
            if (windowAspect > aspectRatio)
            {
                renderSize.y = availSize.y;
                renderSize.x = renderSize.y * aspectRatio;
            }
            else
            {
                renderSize.x = availSize.x;
                renderSize.y = renderSize.x / aspectRatio;
            }

            viewportSize = renderSize;
            float offsetX = (availSize.x - renderSize.x) * 0.5f;
            float offsetY = (availSize.y - renderSize.y) * 0.5f;

            viewportPos = ImGui::GetCursorScreenPos();
            viewportBoundsMin = ImVec2(viewportPos.x + offsetX, viewportPos.y + offsetY);

            ImVec2 cursorPos = ImGui::GetCursorPos();
            if (textureId)
            {
                ImGui::SetCursorPos(ImVec2(cursorPos.x + offsetX, cursorPos.y + offsetY));
                ImGui::Image(textureId, renderSize, ImVec2(0, 1), ImVec2(1, 0));
            }
            else
            {
                ImGui::SetCursorPos(ImVec2(cursorPos.x + availSize.x * 0.5f - 80.0f, cursorPos.y + availSize.y * 0.5f));
                ImGui::Text("No Framebuffer Texture");
            }
        }
        ImGuiWindowFlags GetWindowFlags() override
        {
            return ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        }

    protected:
        void* textureId = nullptr;
        float aspectRatio = 16.0f / 9.0f;
        ImVec2 viewportPos = ImVec2(0, 0);
        ImVec2 viewportSize = ImVec2(0, 0);
        ImVec2 viewportBoundsMin = ImVec2(0, 0);
    };
}
