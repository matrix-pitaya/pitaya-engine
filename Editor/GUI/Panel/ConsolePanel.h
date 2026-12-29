#pragma once

#include<Core/Color/Color.h>
#include<Core/Container/ThreadSafe/ThreadSafeQueue.h>
#include<Core/Utils/Time.h>
#include<Core/Utils/String.h>
#include<Editor/GUI/IconFontCppHeaders/IconsFontAwesome6.h>
#include<Editor/GUI/Panel/Panel.h>
#include<Editor/GUI/Utils/Color.h>
#include<Log/Common/LogLevel.h>
#include<Thread/Common/FuncTable.h>
#include<eastl/string_view.h>
#include<algorithm>
#include<array>
#include<deque>
#include<queue>
#include<utility>

namespace Pitaya::Editor
{
	class ConsolePanel final : public Panel
	{
		friend class  Pitaya::Editor::GUI;
    private:
        struct ConsoleMessage
        {
            ImVec4 color;
            eastl::string message;
            eastl::string_view level;
            std::array<char, 32> time = {};
            std::array<char, 32> thread = {};
        };

    private:
        explicit ConsolePanel(eastl::string_view name = "Console")
            : Panel(name) { }
        ~ConsolePanel() override = default;

    public:
        ConsolePanel(const ConsolePanel&) = delete;
        ConsolePanel& operator=(const ConsolePanel&) = delete;
        ConsolePanel(ConsolePanel&&) = delete;
        ConsolePanel& operator=(ConsolePanel&&) = delete;

    public:
        void Console(Pitaya::Log::LogLevel level, eastl::string_view message)
        {
            ConsoleMessage msg;
            if (!message.empty()) { msg.message = message; }
            Pitaya::Core::CopyStringToBuffer(Pitaya::Thread::GetCurrentThreadName(), msg.thread.data(), msg.thread.size());
            Pitaya::Core::Date(msg.time.data(), msg.time.size());
            switch (level)
            {
                case Pitaya::Log::LogLevel::Info:   
                    msg.color = Pitaya::Editor::ToImVec4(Pitaya::Core::Color::White); 
                    msg.level = "[Info]";
                    break;
                
                case Pitaya::Log::LogLevel::Debug:   
                    msg.color = Pitaya::Editor::ToImVec4(Pitaya::Core::Color::Green); 
                    msg.level = "[Debug]";
                    break;
                
                case Pitaya::Log::LogLevel::Warning: 
                    msg.color = Pitaya::Editor::ToImVec4(Pitaya::Core::Color::Yellow);
                    msg.level = "[Warning]";
                    break;
                
                case Pitaya::Log::LogLevel::Error:   
                    msg.color = Pitaya::Editor::ToImVec4(Pitaya::Core::Color::Red);
                    msg.level = "[Error]";
                    break;
            }
            queue.Push(std::move(msg));
        }

    private:
        void OnImGuiRender() override
        {
            if (renderQueue.empty())
                queue.PopAll(renderQueue);

            while (!renderQueue.empty())
            {
                history.push_back(std::move(renderQueue.front()));
                renderQueue.pop();
            }

            while (history.size() > MaxConsoleMessageCount)
            {
                history.pop_front();
            }

            const auto& style = ImGui::GetStyle();
            const float checkboxWidth = ImGui::GetFrameHeight() + style.ItemInnerSpacing.x + ImGui::CalcTextSize("Auto-Scroll").x;
            const bool compact = ImGui::GetContentRegionAvail().x < checkboxWidth + 2.0f * style.WindowPadding.x;
            const float padding = compact ? style.ItemSpacing.x : style.WindowPadding.x;
            ImGui::SetCursorPosX(padding);
            if (ImGui::Button(compact ? ICON_FA_TRASH_CAN : "Clear")) { history.clear(); }
            if (compact) { ImGui::SetItemTooltip("Clear"); }

            ImGui::SameLine();
            if (ImGui::GetContentRegionAvail().x < (compact ? ImGui::GetFrameHeight() : checkboxWidth) + padding)
            {
                ImGui::NewLine();
                ImGui::SetCursorPosX(padding);
            }
            ImGui::Checkbox(compact ? "###Auto-Scroll" : "Auto-Scroll###Auto-Scroll", &autoScroll);
            if (compact) { ImGui::SetItemTooltip("Auto-Scroll"); }

            ImGui::SameLine();
            const float labelWidth = compact ? 0.0f : style.ItemInnerSpacing.x + ImGui::CalcTextSize("Filter").x;
            if (ImGui::GetContentRegionAvail().x < ImGui::GetFontSize() * 6.0f + labelWidth + padding)
            {
                ImGui::NewLine();
                ImGui::SetCursorPosX(padding);
            }
            const float available = ImGui::GetContentRegionAvail().x - labelWidth - padding;
            const float filterWidth = std::clamp(available, 1.0f, 350.0f);
            if (available > filterWidth)
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + available - filterWidth);
            textFilter.Draw(compact ? "###Filter" : "Filter###Filter", filterWidth);
            if (compact) { ImGui::SetItemTooltip("Filter"); }

            ImGui::Separator();

            ImGuiWindowFlags childFlags = ImGuiWindowFlags_HorizontalScrollbar;
            if (!isFocused) { childFlags |= ImGuiWindowFlags_NoScrollWithMouse; }

            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyle().Colors[ImGuiCol_FrameBg]);
            if (ImGui::BeginChild("ScrollingRegion", ImVec2(0, 0), false, childFlags))
            {
                for (const auto& msg : history)
                {
                    if (!textFilter.PassFilter(msg.message.c_str())) { continue; }
                    ImGui::PushStyleColor(ImGuiCol_Text, msg.color);
                    ImGui::TextUnformatted(msg.level.data());
                    ImGui::SameLine();
                    ImGui::TextUnformatted("[");
                    ImGui::SameLine();
                    ImGui::TextUnformatted(msg.time.data());
                    ImGui::SameLine();
                    ImGui::TextUnformatted("]");
                    ImGui::SameLine();
                    ImGui::TextUnformatted("[");
                    ImGui::SameLine();
                    ImGui::TextUnformatted(msg.thread.data());
                    ImGui::SameLine();
                    ImGui::TextUnformatted("]");
                    ImGui::SameLine();
                    ImGui::TextUnformatted(msg.message.c_str());
                    ImGui::PopStyleColor();
                }

                if (autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
                {
                    ImGui::SetScrollHereY(1.0f);
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleColor();
        }

    private:
        inline static constexpr const uint32_t MaxConsoleMessageCount = 300u;

    private:
        ImGuiTextFilter textFilter;

        Pitaya::Core::ThreadSafeQueue<ConsoleMessage> queue;
        std::queue<ConsoleMessage> renderQueue;
        std::deque<ConsoleMessage> history;
        bool autoScroll = true;
	};
}
