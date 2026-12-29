#pragma once

#include<Editor/GUI/ImGui/imgui.h>
#include<algorithm>
#include<cstddef>

namespace Pitaya::Editor
{
    inline void ShowItemTooltip(const char* text)
    {
        if (ImGui::BeginItemTooltip())
        {
            const float available = ImGui::GetMainViewport()->WorkSize.x - 2.0f * ImGui::GetStyle().WindowPadding.x - 16.0f;
            const float width = std::clamp(available, 1.0f, ImGui::GetFontSize() * 35.0f);
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
            ImGui::TextUnformatted(text);
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
    }

    inline void DrawFieldLabel(const char* label, float minFieldWidth, float labelWidth = 0.0f)
    {
        const float start = ImGui::GetCursorPosX();
        const float offset = std::max(labelWidth, ImGui::CalcTextSize(label).x + ImGui::GetStyle().ItemSpacing.x);
        const bool sameLine = ImGui::GetContentRegionAvail().x >= offset + minFieldWidth;
        if (sameLine)
            ImGui::AlignTextToFramePadding();
        ImGui::PushTextWrapPos(start + std::max(1.0f, ImGui::GetContentRegionAvail().x - 2.0f));
        ImGui::TextUnformatted(label);
        ImGui::PopTextWrapPos();
        if (sameLine)
        {
            ImGui::SameLine();
            ImGui::SetCursorPosX(start + offset);
        }
    }

    template<typename Tab, std::size_t Count, typename DrawTab>
    inline void DrawSettingsLayout(const char* id, const char* const (&tabs)[Count], Tab& selected, DrawTab drawTab)
    {
        const auto& style = ImGui::GetStyle();
        float tabWidth = 0.0f;
        for (const char* label : tabs)
            tabWidth = std::max(tabWidth, ImGui::CalcTextSize(label).x);

        // The left column initially gets one quarter of the panel.
        const bool split = ImGui::GetContentRegionAvail().x >= (tabWidth + 2.0f * (style.WindowPadding.x + style.CellPadding.x)) * 4.0f;
        if (split)
        {
            if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV, ImGui::GetContentRegionAvail()))
                return;

            ImGui::TableSetupColumn("LeftPane", ImGuiTableColumnFlags_WidthStretch, 0.25f);
            ImGui::TableSetupColumn("RightPane", ImGuiTableColumnFlags_WidthStretch, 0.75f);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            if (ImGui::BeginChild("LeftChild", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding))
            {
                const float width = ImGui::GetContentRegionAvail().x;
                for (std::size_t i = 0; i < Count; ++i)
                {
                    const auto tab = static_cast<Tab>(i);
                    if (ImGui::Selectable(tabs[i], selected == tab))
                        selected = tab;
                    if (ImGui::IsItemHovered() && ImGui::CalcTextSize(tabs[i]).x > width)
                        ImGui::SetTooltip("%s", tabs[i]);
                }
            }
            ImGui::EndChild();
            ImGui::TableSetColumnIndex(1);
        }

        if (ImGui::BeginChild("RightChild", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding))
        {
            if constexpr (Count > 1)
            {
                if (!split)
                {
                    int index = static_cast<int>(selected);
                    ImGui::SetNextItemWidth(-1.0f);
                    if (ImGui::Combo("##Category", &index, tabs, static_cast<int>(Count)))
                        selected = static_cast<Tab>(index);
                    ImGui::Spacing();
                }
            }
            drawTab();
        }
        ImGui::EndChild();
        if (split)
            ImGui::EndTable();
    }
}
