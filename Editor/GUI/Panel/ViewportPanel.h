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
            viewportSize = ImVec2(0, 0);
            const ImVec2 available = ImGui::GetContentRegionAvail();
            if (available.x <= 0.0f || available.y <= 0.0f)
                return;

            const ImVec2 origin = ImGui::GetCursorScreenPos();
            if (!textureId)
            {
                constexpr const char* message = "No Framebuffer Texture";
                const ImVec2 size = ImGui::CalcTextSize(message, nullptr, false, available.x);
                const ImVec2 pos(origin.x + ImMax(0.0f, (available.x - size.x) * 0.5f),
                    origin.y + ImMax(0.0f, (available.y - size.y) * 0.5f));
                ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), ImGui::GetFontSize(), pos,
                    ImGui::GetColorU32(ImGuiCol_TextDisabled), message, nullptr, available.x);
                return;
            }

            const float width = ImMin(available.x, available.y * aspectRatio);
            const ImVec2 size(width, width / aspectRatio);
            ImGui::SetCursorScreenPos(ImVec2(origin.x + (available.x - size.x) * 0.5f, origin.y + (available.y - size.y) * 0.5f));
            ImGui::Image(textureId, size, ImVec2(0, 1), ImVec2(1, 0));
            viewportBoundsMin = ImGui::GetItemRectMin();
            viewportSize = ImGui::GetItemRectSize();
        }
        ImGuiWindowFlags GetWindowFlags() override
        {
            return ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        }

    protected:
        void* textureId = nullptr;
        float aspectRatio = 16.0f / 9.0f;
        ImVec2 viewportSize = ImVec2(0, 0);
        ImVec2 viewportBoundsMin = ImVec2(0, 0);
    };
}
