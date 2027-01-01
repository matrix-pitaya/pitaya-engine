#include<Editor/GUI/Panel/HierarchyPanel.h>
#include<Editor/Editor.h>
#include<Editor/GUI/Utils/Layout.h>
#include<Editor/GUI/Utils/ScriptDragDrop.h>
#include<algorithm>

void Pitaya::Editor::HierarchyPanel::OnImGuiRender()
{
    // 绘制场景树主体
    DrawSceneTree();

    // 拖拽到面板最下方空白处：变回根节点末尾
    ImVec2 availSpace = ImGui::GetContentRegionAvail();
    ImGui::Dummy(ImVec2(availSpace.x, std::max(availSpace.y, 40.0f)));

    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_ENTITY"))
        {
            entt::entity draggedEntity = *(const entt::entity*)payload->Data;
            if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
            {
                // 找到当前链表中最后一个根节点
                entt::entity lastRoot = entt::null;
                entt::entity curr = scene->GetECS().GetRootEntity();
                while (curr != entt::null)
                {
                    lastRoot = curr;
                    auto* link = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(curr);
                    curr = link ? link->GetNextSibling() : entt::null;
                }

                // 如果要拖拽的节点本身就是最后一个根节点，则无需操作
                if (draggedEntity != lastRoot)
                {
                    scene->GetECS().SetRelationship(draggedEntity, entt::null, lastRoot);
                }
            }
        }
        ImGui::EndDragDropTarget();
    }

    // 点击空白区域取消选中逻辑
    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered())
    {
		auto& selection = Pitaya::Editor::Editor::Instance().GetGUI().GetContext().Selection;
        if (selection.SelectedEntity != entt::null)
        {
            selection.SelectedEntity = entt::null;
			selection.Type = Pitaya::Editor::GUI::Context::Selection::Type::Entity;
        }
    }

    // 右键弹出创建菜单
    DrawEmptyPopup();
}
void Pitaya::Editor::HierarchyPanel::DrawSceneTree()
{
    if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
    {
        entt::entity curr = scene->GetECS().GetRootEntity();
        while (curr != entt::null)
        {
            // 注意：在循环开始前获取下一个节点，防止操作改变了当前节点的 Next 指针
            auto* link = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(curr);
            entt::entity next = link ? link->GetNextSibling() : entt::null;
            DrawEntityNode(scene, curr);
            curr = next;
        }
    }
}
void Pitaya::Editor::HierarchyPanel::DrawEntityNode(Pitaya::Runtime::GameScene* scene, entt::entity entity)
{
    // 获取基础组件信息
    auto* metadata = scene->GetECS().GetComponent<Pitaya::Runtime::Metadata>(entity);
    auto* link = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(entity);
    const char* name = metadata ? metadata->GetName().data() : "[Error] UnMetadata";
    bool hasChildren = link && link->GetFirstChild() != entt::null;

    // 活性状态视觉处理
    bool isSelfActive = metadata ? metadata->IsActive() : true;
    bool isHierarchyActive = !scene->GetECS().HasComponent<Pitaya::Runtime::Disabled>(entity);

    bool pushedColor = false;
    if (!isSelfActive)
    {
        // 自身被禁用：深灰色
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
        pushedColor = true;
    }
    else if (!isHierarchyActive)
    {
        // 自身开着，但父级是关着的 (层级禁用)：半透明淡灰色
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 0.4f));
        pushedColor = true;
    }

    // 配置 TreeNode 标志位
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth |
        ImGuiTreeNodeFlags_OpenOnDoubleClick;

    auto& selection = Pitaya::Editor::Editor::Instance().GetGUI().GetContext().Selection;
    if (!hasChildren) { flags |= ImGuiTreeNodeFlags_Leaf; }
    if (selection.SelectedEntity == entity) { flags |= ImGuiTreeNodeFlags_Selected; }

    // 绘制节点主体
    bool opened = ImGui::TreeNodeEx((void*)(intptr_t)entity, flags, "%s", name);

    // 绘制完 Label 立即还原颜色，避免颜色污染子节点列表
    if (pushedColor) { ImGui::PopStyleColor(); }
    if (ImGui::IsItemHovered() && ImGui::CalcTextSize(name).x + ImGui::GetTreeNodeToLabelSpacing() > ImGui::GetItemRectSize().x)
        ShowItemTooltip(name);

    // 拖拽源 (Drag Source
    if (ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload("HIERARCHY_ENTITY", &entity, sizeof(entt::entity));
        ImGui::Text("Move %s", name);
        ImGui::EndDragDropSource();
    }

    // 拖拽目标 (Drag Target)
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

                // A. 顶部区域：插在当前节点之前 (Sibling)
                if (mouseY < itemRectMinY + itemHeight * 0.25f)
                {
                    drawList->AddLine(ImVec2(lineX, itemRectMinY), ImVec2(lineX + lineW, itemRectMinY), ImColor(255, 255, 0), 2.0f);
                    if (payload->IsDelivery())
                    {
                        auto* selfLink = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(entity);
                        entt::entity prevSibling = selfLink->GetPreviousSibling();
                        if (draggedEntity != prevSibling) // 防止重复设置
                        {
                            scene->GetECS().SetRelationship(draggedEntity, parentId, prevSibling);
                        }
                    }
                }
                // B. 底部区域：插在当前节点之后 (Sibling)
                else if (mouseY > itemRectMaxY - itemHeight * 0.25f)
                {
                    drawList->AddLine(ImVec2(lineX, itemRectMaxY), ImVec2(lineX + lineW, itemRectMaxY), ImColor(255, 255, 0), 2.0f);
                    if (payload->IsDelivery())
                    {
                        scene->GetECS().SetRelationship(draggedEntity, parentId, entity);
                    }
                }
                // C. 中间区域：成为当前节点的子物体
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

    // 双击聚焦
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
    {
        if (auto* transform = scene->GetECS().GetComponent<Pitaya::Runtime::Transform>(entity))
        {
            Pitaya::Editor::Editor::Instance().GetCamera().Focus(transform->GetWorldPosition());
        }
    }

    // 点击选中
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left) || ImGui::IsItemClicked(ImGuiMouseButton_Right))
    {
        if (selection.SelectedEntity != entity)
        {
            selection.SelectedEntity = entity;
            selection.Type = Pitaya::Editor::GUI::Context::Selection::Type::Entity;
        }
    }

    // 右键上下文菜单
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

    // 递归渲染子节点
    if (opened)
    {
        if (hasChildren)
        {
            entt::entity currChild = link->GetFirstChild();
            while (currChild != entt::null)
            {
                auto* childLink = scene->GetECS().GetComponent<Pitaya::Runtime::ChildLink>(currChild);
                entt::entity nextChild = childLink ? childLink->GetNextSibling() : entt::null;

                // 递归调用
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
