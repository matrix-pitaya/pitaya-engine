#pragma once

#include<Editor/GUI/ImGui/imgui.h>
#include<Editor/GUI/ImGui/imgui_internal.h>

#include<eastl/string.h>
#include<eastl/string_view.h>

namespace Pitaya::Editor
{
    class GUI;
	class Panel
	{
        friend class Pitaya::Editor::GUI;

    protected:
        struct ContextMenuStyle
        {
            ContextMenuStyle()
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f, 10.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImGui::GetStyleColorVec4(ImGuiCol_SliderGrabActive));
                ImGui::SetNextWindowSizeConstraints(ImVec2(ImGui::GetFontSize() * 11.0f, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
            }
            ~ContextMenuStyle()
            {
                ImGui::PopStyleColor();
                ImGui::PopStyleVar(3);
            }
        };

    protected:
        explicit Panel(eastl::string_view name)
            : name(name.empty() ? "" : name.data(), name.size()) {}
        virtual ~Panel() = default;

    public:
        Panel(const Panel&) = delete;
        Panel& operator=(const Panel&) = delete;
        Panel(Panel&&) = delete;
        Panel& operator=(Panel&&) = delete;

    private:
        void Draw()
        {
            if (!isOpen) 
            { 
                isVisable = false;
                return;
            }

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            isVisable = ImGui::Begin(name.c_str(), &isOpen, GetWindowFlags());
            ImGui::PopStyleVar();
            if (isVisable)
            {
                isVisable = !ImGui::GetCurrentWindow()->SkipItems;
                isFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
                isHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
                if (isVisable) { OnImGuiRender(); }
            }
            ImGui::End();
        }

    private:
        inline void Open() noexcept
        {
            isOpen = true; 
        }
        inline void Close() noexcept
        { 
            isOpen = false;
        }
        inline void Toggle() noexcept
        { 
            isOpen = !isOpen;
        }

    public:
        inline bool GetOpenState() const noexcept
        {
            return isOpen; 
        }
        inline bool GetIsFocused() const noexcept
        {
            return isFocused;
        }
        inline bool GetIsHovered() const noexcept
        {
            return isHovered;
        }
        inline bool GetIsVisable() const noexcept
        {
            return isVisable;
        }
        inline eastl::string_view GetName() const noexcept
        {
            return name;
        }

    protected:
        // subclasses have to implement the actual drawing logic to draw specific buttons and text.
        virtual void OnImGuiRender() = 0;           

        // subclasses can override this to change window properties
        virtual ImGuiWindowFlags GetWindowFlags()   
        {
            return ImGuiWindowFlags_None;
        }

    protected:
        eastl::string name;
        bool isOpen = true;
        bool isFocused = false;
        bool isHovered = false;
        bool isVisable = false;
	};
}
