#pragma once

#include<Editor/GUI/Panel/Panel.h>

#include<eastl/string_view.h>

namespace Pitaya::Editor
{
    class ProfilerPanel final : public Panel
    {
        friend class Pitaya::Editor::GUI;
    private:
        explicit ProfilerPanel(eastl::string_view name = "Profiler")
            : Panel(name) {}
        ~ProfilerPanel() override = default;

    public:
        ProfilerPanel(const ProfilerPanel&) = delete;
        ProfilerPanel& operator=(const ProfilerPanel&) = delete;
        ProfilerPanel(ProfilerPanel&&) = delete;
        ProfilerPanel& operator=(ProfilerPanel&&) = delete;

    public:
        void OnImGuiRender() override;

    private:
        void DrawMemory();
    };
}
