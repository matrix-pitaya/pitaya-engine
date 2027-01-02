#pragma once

#include<Editor/GUI/Panel/Panel.h>
#include<Editor/GUI/IconFontCppHeaders/IconsFontAwesome6.h>
#include<Core/Identifier/GUID.h>
#include<Asset/Common/Material.h>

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

    private:
        struct MaterialEditor
        {
            Pitaya::Asset::AssetRef<Pitaya::Asset::Material> Source;
            Pitaya::Asset::AssetRef<Pitaya::Asset::Shader> Shader;
            Pitaya::Asset::MaterialData Data;
            Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle LayoutHandle;
            eastl::vector<Pitaya::Asset::AssetRef<Pitaya::Asset::Texture>> Textures;
            eastl::vector<AssetLabel> TextureLabels;
            AssetLabel ShaderLabel;
            std::filesystem::file_time_type Modified = {};
            std::string Name;
            uint32_t SortId = 0;
            bool Dirty = false;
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
        void DrawMaterialProperties();
        void SaveMaterial();

    private:
        eastl::string entityName;
        ImGuiTextBuffer scriptLabel;
        AssetLabels assetLabels;
        MaterialEditor materialEditor;
    };
}
