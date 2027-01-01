#pragma once

#include<Editor/GUI/Panel/Panel.h>
#include<Editor/GUI/IconFontCppHeaders/IconsFontAwesome6.h>
#include<Core/Identifier/GUID.h>

#include<eastl/string.h>
#include<eastl/string_view.h>
#include<eastl/vector.h>

namespace Pitaya::Editor
{
    class InspectorPanel final : public Panel
    {
        friend class Pitaya::Editor::GUI;
    private:
        explicit InspectorPanel(eastl::string_view name = "Inspector")
            : Panel(name) {}
        ~InspectorPanel() override = default;

    public:
        struct AssetLabel
        {
            Pitaya::Core::GUID Id;
            uint64_t Revision = 0;
            eastl::string Path;
        };
        struct AssetLabels
        {
            AssetLabel Mesh;
            AssetLabel Target;
            eastl::vector<AssetLabel> Materials;
        };

    public:
        InspectorPanel(const InspectorPanel&) = delete;
        InspectorPanel& operator=(const InspectorPanel&) = delete;
        InspectorPanel(InspectorPanel&&) = delete;
        InspectorPanel& operator=(InspectorPanel&&) = delete;

    private:
        void OnImGuiRender() override;

    private:
        void DrawEntity();
        void DrawFile();

    private:
        eastl::string entityName;
        ImGuiTextBuffer scriptLabel;
        AssetLabels assetLabels;
    };
}
