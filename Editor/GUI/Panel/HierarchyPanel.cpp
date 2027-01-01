#include<Editor/GUI/Panel/HierarchyPanel.h>
#include<Editor/Editor.h>
#include<Editor/GUI/Utils/Layout.h>
#include<Editor/GUI/Utils/ScriptDragDrop.h>
#include<algorithm>

void Pitaya::Editor::HierarchyPanel::OnImGuiRender()
{
    // Draw the scene hierarchy.
    DrawSceneTree();

    // Drop below the tree to move an entity to the end of the root list.
    ImVec2 availSpace = ImGui::GetContentRegionAvail();
    ImGui::Dummy(ImVec2(availSpace.x, std::max(availSpace.y, 40.0f)));

    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_ENTITY"))
        {
            entt::entity draggedEntity = *(const entt::entity*)payload->Data;
            if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
            {
                // Find the last root in the sibling list.
                entt::entity lastRoot = entt::null;
                entt::entity curr = scene->GetECS().GetRootEntity();
                while (curr != entt::null)
                {
                    lastRoot = curr;
                    auto* link = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(curr);
                    curr = link ? link->GetNextSibling() : entt::null;
                }

                // Skip the move if the entity is already the last root.
                if (draggedEntity != lastRoot)
                {
                    scene->GetECS().SetRelationship(draggedEntity, entt::null, lastRoot);
                }
            }
        }
        ImGui::EndDragDropTarget();
    }

    // Clear the selection when the user clicks empty space.
    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered())
    {
		auto& selection = Pitaya::Editor::Editor::Instance().GetGUI().GetContext().Selection;
        if (selection.SelectedEntity != entt::null)
        {
            selection.SelectedEntity = entt::null;
			selection.Type = Pitaya::Editor::GUI::Context::Selection::Type::Entity;
        }
    }

    // Right-click to open the creation menu.
    DrawEmptyPopup();
}
void Pitaya::Editor::HierarchyPanel::DrawSceneTree()
{
    if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
    {
        entt::entity curr = scene->GetECS().GetRootEntity();
        while (curr != entt::null)
        {
            // Save the next sibling before drawing the node, which may change its links.
            auto* link = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(curr);
            entt::entity next = link ? link->GetNextSibling() : entt::null;
            DrawEntityNode(scene, curr);
            curr = next;
        }
    }
}
void Pitaya::Editor::HierarchyPanel::DrawEntityNode(Pitaya::Runtime::GameScene* scene, entt::entity entity)
{
    // Read the entity metadata and hierarchy links.
    auto* metadata = scene->GetECS().GetComponent<Pitaya::Runtime::Metadata>(entity);
    auto* link = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(entity);
    const char* name = metadata ? metadata->GetName().data() : "[Error] UnMetadata";
    bool hasChildren = link && link->GetFirstChild() != entt::null;

    // Choose the label color based on the active state.
    bool isSelfActive = metadata ? metadata->IsActive() : true;
    bool isHierarchyActive = !scene->GetECS().HasComponent<Pitaya::Runtime::Disabled>(entity);

    bool pushedColor = false;
    if (!isSelfActive)
    {
        // Use dark gray for an entity disabled directly.
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
        pushedColor = true;
    }
    else if (!isHierarchyActive)
    {
        // Use translucent gray when an ancestor disables this entity.
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 0.4f));
        pushedColor = true;
    }

    // Configure the tree node flags.
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth |
        ImGuiTreeNodeFlags_OpenOnDoubleClick;

    auto& selection = Pitaya::Editor::Editor::Instance().GetGUI().GetContext().Selection;
    if (!hasChildren) { flags |= ImGuiTreeNodeFlags_Leaf; }
    if (selection.SelectedEntity == entity) { flags |= ImGuiTreeNodeFlags_Selected; }

    // Draw the node label and expander.
    bool opened = ImGui::TreeNodeEx((void*)(intptr_t)entity, flags, "%s", name);

    // Restore the label color before drawing child nodes.
    if (pushedColor) { ImGui::PopStyleColor(); }
    if (ImGui::IsItemHovered() && ImGui::CalcTextSize(name).x + ImGui::GetTreeNodeToLabelSpacing() > ImGui::GetItemRectSize().x)
        ShowItemTooltip(name);

    // Drag source
    if (ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload("HIERARCHY_ENTITY", &entity, sizeof(entt::entity));
        ImGui::Text("Move %s", name);
        ImGui::EndDragDropSource();
    }

    // Drop target
    if (ImGui::BeginDragDropTarget())
    {
        if (ScriptDragDrop::Accept(Editor::Instance().GetScriptRegistry(), scene, entity))
        {
            selection.SelectedEntity = entity;
            selection.Type = Pitaya::Editor::GUI::Context::Selection::Type::Entity;
        }
        else if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_ENTITY", ImGuiDragDropFlags_AcceptBeforeDelivery))
        {
            entt::entity draggedEntity = *(const entt::entity*)payload->Data;

            if (draggedEntity != entity)
            {
                float mouseY = ImGui::GetMousePos().y;
                float itemRectMinY = ImGui::GetItemRectMin().y;
                float itemRectMaxY = ImGui::GetItemRectMax().y;
                float itemHeight = itemRectMaxY - itemRectMinY;

                auto* parentComp = scene->GetECS().GetComponent<Pitaya::Runtime::Parent>(entity);
                entt::entity parentId = parentComp ? parentComp->GetId() : entt::null;

                ImDrawList* drawList = ImGui::GetWindowDrawList();
                float lineX = ImGui::GetItemRectMin().x;
                float lineW = ImGui::GetItemRectSize().x;

                // Drop in the top quarter to insert a sibling before this node.
                if (mouseY < itemRectMinY + itemHeight * 0.25f)
                {
                    drawList->AddLine(ImVec2(lineX, itemRectMinY), ImVec2(lineX + lineW, itemRectMinY), ImColor(255, 255, 0), 2.0f);
                    if (payload->IsDelivery())
                    {
                        auto* selfLink = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(entity);
                        entt::entity prevSibling = selfLink->GetPreviousSibling();
                        if (draggedEntity != prevSibling) // Skip the move if the node is already in place.
                        {
                            scene->GetECS().SetRelationship(draggedEntity, parentId, prevSibling);
                        }
                    }
                }
                // Drop in the bottom quarter to insert a sibling after this node.
                else if (mouseY > itemRectMaxY - itemHeight * 0.25f)
                {
                    drawList->AddLine(ImVec2(lineX, itemRectMaxY), ImVec2(lineX + lineW, itemRectMaxY), ImColor(255, 255, 0), 2.0f);
                    if (payload->IsDelivery())
                    {
                        scene->GetECS().SetRelationship(draggedEntity, parentId, entity);
                    }
                }
                // Drop in the middle to make the dragged entity a child of this node.
                else
                {
                    if (payload->IsDelivery())
                    {
                        scene->GetECS().SetRelationship(draggedEntity, entity, entt::null);
                    }
                }
            }
        }
        ImGui::EndDragDropTarget();
    }

    // Double-click to focus the editor camera on the entity.
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
    {
        if (auto* transform = scene->GetECS().GetComponent<Pitaya::Runtime::Transform>(entity))
        {
            Pitaya::Editor::Editor::Instance().GetCamera().Focus(transform->GetWorldPosition());
        }
    }

    // Select the entity on either mouse click.
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left) || ImGui::IsItemClicked(ImGuiMouseButton_Right))
    {
        if (selection.SelectedEntity != entity)
        {
            selection.SelectedEntity = entity;
            selection.Type = Pitaya::Editor::GUI::Context::Selection::Type::Entity;
        }
    }

    // Open the context menu on right-click.
    if (ImGui::BeginPopupContextItem())
    {
        if (ImGui::MenuItemEx("Delete Entity", ICON_FA_TRASH_CAN))
        {
            if (selection.SelectedEntity == entity)
            {
                selection.SelectedEntity = entt::null;
                selection.Type = Pitaya::Editor::GUI::Context::Selection::Type::Entity;
            }
            scene->GetECS().DestroyEntity(entity);
        }
        ImGui::EndPopup();
    }

    // Draw the child nodes recursively.
    if (opened)
    {
        if (hasChildren)
        {
            entt::entity currChild = link->GetFirstChild();
            while (currChild != entt::null)
            {
                auto* childLink = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(currChild);
                entt::entity nextChild = childLink ? childLink->GetNextSibling() : entt::null;

                // Descend into the child subtree.
                DrawEntityNode(scene, currChild);

                currChild = nextChild;
            }
        }
        ImGui::TreePop();
    }
}
void Pitaya::Editor::HierarchyPanel::DrawEmptyPopup()
{
    ContextMenuStyle style;
    if (!ImGui::BeginPopupContextWindow("PanelEmptySpaceMenu", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
        return;

    ImGui::TextDisabled("Create");
    ImGui::Separator();
    if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
    {
        auto& ecs = scene->GetECS();
        if (ImGui::MenuItemEx("Empty", ICON_FA_VECTOR_SQUARE))
            ecs.CreateEntity("Empty");
        if (ImGui::MenuItemEx("Cube", ICON_FA_CUBE))
            ecs.AddComponent<Pitaya::Runtime::MeshRenderer>(ecs.CreateEntity("Cube")).LoadMesh(Pitaya::Asset::Mesh::Cube);
        if (ImGui::MenuItemEx("Sphere", ICON_FA_CIRCLE))
            ecs.AddComponent<Pitaya::Runtime::MeshRenderer>(ecs.CreateEntity("Sphere")).LoadMesh(Pitaya::Asset::Mesh::Sphere);
        if (ImGui::MenuItemEx("Panel", ICON_FA_SQUARE))
            ecs.AddComponent<Pitaya::Runtime::MeshRenderer>(ecs.CreateEntity("Panel")).LoadMesh(Pitaya::Asset::Mesh::Panel);
    }
    else
    {
        ImGui::TextDisabled("No active scene");
    }
    ImGui::EndPopup();
}
