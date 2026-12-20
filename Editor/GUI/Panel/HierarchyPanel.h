#pragma once

#include<Editor/GUI/Panel/Panel.h>
#include<Runtime/Common/FuncTable.h>
#include<Runtime/GameScene.h>
#include<Runtime/Component/Camera.h>
#include<Runtime/Component/Metadata.h>
#include<Runtime/Component/Parent.h>
#include<Runtime/Component/MeshRenderer.h>
#include<Asset/Common/Mesh.h>

#include<eastl/string_view.h>
#include<functional>

namespace Pitaya::Editor
{
    class HierarchyPanel final : public Panel
    {
        friend class Pitaya::Editor::GUI;

    private:
        explicit HierarchyPanel(eastl::string_view name = "Hierarchy")
            : Panel(name) { }
        ~HierarchyPanel() override = default;

    public:
        HierarchyPanel(const HierarchyPanel&) = delete;
        HierarchyPanel& operator=(const HierarchyPanel&) = delete;

    private:
        void OnImGuiRender() override;

    private:
        void DrawSceneTree();
        void DrawEntityNode(Pitaya::Runtime::GameScene*, entt::entity);
        void DrawEmptyPopup();
    };
}
