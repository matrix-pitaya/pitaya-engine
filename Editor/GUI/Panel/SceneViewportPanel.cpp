#include<Editor/GUI/Panel/SceneViewportPanel.h>
#include<Editor/GUI/IconFontCppHeaders/IconsFontAwesome6.h>
#include<Editor/Editor.h>
#include<Editor/GUI/Utils/AssetDragDrop.h>
#include<Runtime/Component/MeshRenderer.h>
#include<Runtime/Common/FuncTable.h>
#include<Runtime/GameScene.h>
#include<Runtime/Component/Disabled.h>
#include<Runtime/Component/Light.h>
#include<Core/Utils/Math.h>
#include<gtc/epsilon.hpp>

void Pitaya::Editor::SceneViewportPanel::AcceptAssets()
{
    if (!ImGui::GetDragDropPayload())
        return;

    const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion();
    if (!scene)
        return;
    if (const auto id = AssetDragDrop::Accept<Pitaya::Asset::SkyBox>())
    {
        scene->GetInfo().SkyBox = Pitaya::Asset::LoadAsset<Pitaya::Asset::SkyBox>(id);
        return;
    }
    if (const auto id = AssetDragDrop::Accept<Pitaya::Asset::Mesh>())
    {
        std::filesystem::path path;
        if (!Pitaya::Asset::GetAssetPathByGUID(id, path))
            return;

        const auto name = path.stem().u8string();
        auto& ecs = scene->GetECS();
        const auto entity = ecs.CreateEntity(eastl::string_view(reinterpret_cast<const char*>(name.data()), name.size()));
        ecs.AddComponent<Pitaya::Runtime::MeshRenderer>(entity).LoadMesh(id);
        auto& selection = Pitaya::Editor::Editor::Instance().GetGUI().GetContext().Selection;
        selection.Type = GUI::Context::Selection::Type::Entity;
        selection.SelectedEntity = entity;
    }
}
void Pitaya::Editor::SceneViewportPanel::DrawMenuBar()
{
    if (ImGui::BeginMenuBar())
    {
		// Gizmos menu
        const float menuWidth = ImGui::CalcTextSize(ICON_FA_SHAPES " Gizmos").x + ImGui::CalcTextSize(ICON_FA_CAMERA " View").x;
        const float iconWidth = ImGui::CalcTextSize(ICON_FA_SHAPES ICON_FA_CAMERA).x;
        const float available = ImGui::GetContentRegionAvail().x - 4.0f * ImGui::GetStyle().ItemSpacing.x;
        const bool overflow = available < iconWidth;
        const bool compact = !overflow && available < menuWidth;
        if (overflow && !ImGui::BeginMenu(ICON_FA_BARS))
        {
            ImGui::EndMenuBar();
            return;
        }
        if (ImGui::BeginMenu(compact ? ICON_FA_SHAPES "###Gizmos" : ICON_FA_SHAPES " Gizmos###Gizmos"))
        {
            auto& gizmoState = Pitaya::Editor::Editor::Instance().GetGUI().GetContext().GizmoState;
            ImGui::MenuItem(ICON_FA_VIDEO "  Cameras", nullptr, &gizmoState.ShowCameraGizmo);
            ImGui::MenuItem(ICON_FA_LIGHTBULB "  Lights", nullptr, &gizmoState.ShowLightGizmo);
            ImGui::MenuItem(ICON_FA_BORDER_ALL "  Grid", nullptr, &gizmoState.ShowGrid);
            ImGui::MenuItem(ICON_FA_CUBES "  Colliders", nullptr, &gizmoState.ShowColliders);
            ImGui::EndMenu();
        }

        // Viewport menu
        if (ImGui::BeginMenu(compact ? ICON_FA_CAMERA "###View" : ICON_FA_CAMERA " View###View"))
        {
            if (ImGui::MenuItem("Reset Skybox"))
            {
                if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
                    scene->GetInfo().SkyBox = Pitaya::Asset::LoadAsset<Pitaya::Asset::SkyBox>(Pitaya::Asset::SkyBox::Default);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Perspective")) 
            { 
                // TODO Switch between perspective and orthographic projection.
            }
            if (ImGui::MenuItem("Top", "Num 7")) 
            { 
                
            }
            if (ImGui::MenuItem("Front", "Num 1")) 
            { 
                
            }
            ImGui::EndMenu();
        }

        if (overflow)
            ImGui::EndMenu();
        ImGui::EndMenuBar();
    }
}
void Pitaya::Editor::SceneViewportPanel::DrawGizmos()
{
	const auto& context = Pitaya::Editor::Editor::Instance().GetGUI().GetContext();
    const auto& toolState = context.ToolState;
	const auto& gizmoState = context.GizmoState;
	const auto& selection = context.Selection;

    auto& editorCamera = Pitaya::Editor::Editor::Instance().GetCamera();
    const auto& editorCameraView = editorCamera.GetCameraSnapshot().View;
    const auto& editorCameraProjection = editorCamera.GetCameraSnapshot().Projection;
    const auto& editorCameraViewProj = editorCamera.GetCameraSnapshot().ViewProjection;     // Editor camera view-projection matrix

    const float viewportWidth = viewportSize.x;
    const float viewportHeight = viewportSize.y;
    ImGuizmo::SetDrawlist();
    ImGuizmo::SetRect(viewportBoundsMin.x, viewportBoundsMin.y, viewportWidth, viewportHeight);
    ImGuizmo::SetOrthographic(editorCamera.GetCameraState().Type == Pitaya::Core::CameraType::Orthographic);

    // Size the view gizmo in the top-right corner.
    const float viewSize = ImMin(80.0f, viewportHeight * 0.35f);
    const ImVec2 viewManipulatePos(viewportBoundsMin.x + viewportWidth - viewSize, viewportBoundsMin.y);
    glm::mat4 dummyViewMatrix = editorCameraView;
    ImGuizmo::ViewManipulate(
        glm::value_ptr(dummyViewMatrix),
        10.0f,
        viewManipulatePos,
        ImVec2(viewSize, viewSize),
        0x00000000U);
    if (glm::any(glm::epsilonNotEqual(dummyViewMatrix[0], editorCameraView[0], 0.001f)) ||
        glm::any(glm::epsilonNotEqual(dummyViewMatrix[1], editorCameraView[1], 0.001f)) ||
        glm::any(glm::epsilonNotEqual(dummyViewMatrix[2], editorCameraView[2], 0.001f)) ||
        glm::any(glm::epsilonNotEqual(dummyViewMatrix[3], editorCameraView[3], 0.001f)))
    { editorCamera.ApplyViewMatrix(dummyViewMatrix); }  

    if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
    {
        // Draw billboard icons.
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        ImDrawList* drawList = window->DrawList;
        if (gizmoState.ShowCameraGizmo)
        {
            for (auto [entity, camera, transform] : scene->GetECS().GetView<Pitaya::Runtime::Camera, Pitaya::Runtime::Transform>(entt::exclude<Pitaya::Runtime::Disabled>).each()) // Visit enabled cameras in the scene.
            {
                glm::vec3 worldPos = transform.GetWorldPosition();  // Scene camera position in world space
                glm::vec4 clipSpacePos = editorCameraViewProj * glm::vec4(worldPos, 1.0f);    // Project into clip space.
                if (clipSpacePos.w <= 0.2f) { continue; }  // Skip icons behind or too close to the editor camera.
                glm::vec3 ndcSpacePos = glm::vec3(clipSpacePos) / clipSpacePos.w;   // Divide by w to obtain normalized device coordinates.
                ImVec2 screenPos = ImVec2(
                    viewportBoundsMin.x + (ndcSpacePos.x + 1.0f) * 0.5f * viewportWidth,
                    viewportBoundsMin.y + (1.0f - ndcSpacePos.y) * 0.5f * viewportHeight); // Flip Y because screen coordinates increase downward.
                ImU32 iconColor = IM_COL32(255, 255, 255, 200);
                const char* icon = ICON_FA_VIDEO;
                ImFont* font = ImGui::GetFont(); // Current UI font
                float iconSize = 32.0f;          // Icon size in pixels
                ImVec2 textSize = font->CalcTextSizeA(iconSize, FLT_MAX, 0.0f, icon);
                screenPos.x -= textSize.x * 0.5f;
                screenPos.y -= textSize.y * 0.5f;
                drawList->AddText(font, iconSize, screenPos, iconColor, icon);

                // Draw the selected camera's frustum. TODO Move this pass to the render pipeline.
                if (selection.SelectedEntity == entity)
                {
                    const auto frustum = camera.GetCameraState().BuildSnapshot(transform.GetWorldPosition(), transform.GetWorldForward(), transform.GetWorldUp()).CreateFrustum();
                    const auto& pLeft = frustum.Planes[0];
                    const auto& pRight = frustum.Planes[1];
                    const auto& pBottom = frustum.Planes[2];
                    const auto& pTop = frustum.Planes[3];
                    const auto& pNear = frustum.Planes[4];
                    const auto& pFar = frustum.Planes[5];

                    glm::vec3 worldCorners[8] = {
                        // Near plane corners 0-3 run from bottom left to bottom right, top right and top left.
                        Pitaya::Core::CalculatePlaneIntersection(pNear, pBottom, pLeft),
                        Pitaya::Core::CalculatePlaneIntersection(pNear, pBottom, pRight),
                        Pitaya::Core::CalculatePlaneIntersection(pNear, pTop, pRight),
                        Pitaya::Core::CalculatePlaneIntersection(pNear, pTop, pLeft),

                        // Far plane corners 4-7 follow the same winding as the near plane.
                        Pitaya::Core::CalculatePlaneIntersection(pFar, pBottom, pLeft),
                        Pitaya::Core::CalculatePlaneIntersection(pFar, pBottom, pRight),
                        Pitaya::Core::CalculatePlaneIntersection(pFar, pTop, pRight),
                        Pitaya::Core::CalculatePlaneIntersection(pFar, pTop, pLeft) };
                   
                    // Draw the wireframe frustum with ImGui.
                    ImDrawList* drawList = ImGui::GetWindowDrawList();
                    constexpr const ImU32 ColorDef = IM_COL32(255, 255, 255, 180);
                    constexpr const float Thickness = 1.0f; // Use thin lines for the frustum.
                    auto ImGuiDrawLine = [&](const glm::vec3& worldA, const glm::vec3& worldB)
                        {
                            glm::vec4 clipA = editorCameraViewProj * glm::vec4(worldA, 1.0f);
                            glm::vec4 clipB = editorCameraViewProj * glm::vec4(worldB, 1.0f);
                            if ([](glm::vec4& clipA, glm::vec4& clipB) -> bool
                                {
                                    constexpr const float W_MIN = 0.1f; // Keep w away from zero during the perspective divide.
                                    // Skip segments with both endpoints behind the clipping plane.
                                    if (clipA.w < W_MIN && clipB.w < W_MIN) { return false; }
                                    // Clip a segment that crosses the plane.
                                    if (clipA.w < W_MIN || clipB.w < W_MIN)
                                    {
                                        // Find the interpolation factor where w reaches W_MIN.
                                        float t = (W_MIN - clipA.w) / (clipB.w - clipA.w);
                                        glm::vec4 intersect = clipA + t * (clipB - clipA); // Intersection in clip space
                                        // Replace the hidden endpoint with the intersection.
                                        if (clipA.w < W_MIN) { clipA = intersect; }
                                        else { clipB = intersect; }
                                    }
                                    return true;
                                }(clipA, clipB))
                            {
                                glm::vec3 ndcA = glm::vec3(clipA) / clipA.w;
                                glm::vec3 ndcB = glm::vec3(clipB) / clipB.w;

                                // Map the clipped segment to ImGui screen coordinates.
                                ImVec2 screenA(viewportBoundsMin.x + (ndcA.x + 1.0f) * 0.5f * viewportSize.x,
                                    viewportBoundsMin.y + (1.0f - ndcA.y) * 0.5f * viewportSize.y);
                                ImVec2 screenB(viewportBoundsMin.x + (ndcB.x + 1.0f) * 0.5f * viewportSize.x,
                                    viewportBoundsMin.y + (1.0f - ndcB.y) * 0.5f * viewportSize.y);

                                drawList->AddLine(screenA, screenB, ColorDef, Thickness);
                            }
                        };

                    // Draw the near plane through corners 0-3.
                    ImGuiDrawLine(worldCorners[0], worldCorners[1]); ImGuiDrawLine(worldCorners[1], worldCorners[2]);
                    ImGuiDrawLine(worldCorners[2], worldCorners[3]); ImGuiDrawLine(worldCorners[3], worldCorners[0]);

                    // Draw the far plane through corners 4-7.
                    ImGuiDrawLine(worldCorners[4], worldCorners[5]); ImGuiDrawLine(worldCorners[5], worldCorners[6]);
                    ImGuiDrawLine(worldCorners[6], worldCorners[7]); ImGuiDrawLine(worldCorners[7], worldCorners[4]);

                    // Connect corresponding corners of both planes.
                    ImGuiDrawLine(worldCorners[0], worldCorners[4]); ImGuiDrawLine(worldCorners[1], worldCorners[5]);
                    ImGuiDrawLine(worldCorners[2], worldCorners[6]); ImGuiDrawLine(worldCorners[3], worldCorners[7]);
                }
            }
        }

        if (gizmoState.ShowLightGizmo)
        {
            auto DrawGizmoLine = [&](const glm::vec3& worldA, const glm::vec3& worldB, ImU32 color, float thickness = 1.0f)
                {
                    glm::vec4 clipA = editorCameraViewProj * glm::vec4(worldA, 1.0f);
                    glm::vec4 clipB = editorCameraViewProj * glm::vec4(worldB, 1.0f);
                    constexpr const float W_MIN = 0.1f;
                    if (clipA.w < W_MIN && clipB.w < W_MIN) { return; }
                    if (clipA.w < W_MIN || clipB.w < W_MIN)
                    {
                        float t = (W_MIN - clipA.w) / (clipB.w - clipA.w);
                        glm::vec4 intersect = clipA + t * (clipB - clipA);
                        if (clipA.w < W_MIN) { clipA = intersect; }
                        else { clipB = intersect; }
                    }
                    glm::vec3 ndcA = glm::vec3(clipA) / clipA.w;
                    glm::vec3 ndcB = glm::vec3(clipB) / clipB.w;
                    ImVec2 screenA(viewportBoundsMin.x + (ndcA.x + 1.0f) * 0.5f * viewportWidth,
                        viewportBoundsMin.y + (1.0f - ndcA.y) * 0.5f * viewportHeight);
                    ImVec2 screenB(viewportBoundsMin.x + (ndcB.x + 1.0f) * 0.5f * viewportWidth,
                        viewportBoundsMin.y + (1.0f - ndcB.y) * 0.5f * viewportHeight);
                    drawList->AddLine(screenA, screenB, color, thickness);
                };
            auto DrawGizmoCircle = [&](const glm::vec3& center, const glm::vec3& right, const glm::vec3& up, float radius, ImU32 color, int segments = 32)
                {
                    float angleStep = glm::two_pi<float>() / segments;
                    glm::vec3 prevPoint = center + right * radius;
                    for (int i = 1; i <= segments; ++i)
                    {
                        float angle = i * angleStep;
                        glm::vec3 nextPoint = center + right * (radius * cos(angle)) + up * (radius * sin(angle));
                        DrawGizmoLine(prevPoint, nextPoint, color);
                        prevPoint = nextPoint;
                    }
                };

            for (auto [entity, light, transform] : scene->GetECS().GetView<Pitaya::Runtime::Light, Pitaya::Runtime::Transform>(entt::exclude<Pitaya::Runtime::Disabled>).each())
            {
                glm::vec3 worldPos = transform.GetWorldPosition();

                glm::vec4 clipSpacePos = editorCameraViewProj * glm::vec4(worldPos, 1.0f);
                if (clipSpacePos.w > 0.2f)
                {
                    glm::vec3 ndcSpacePos = glm::vec3(clipSpacePos) / clipSpacePos.w;
                    ImVec2 screenPos = ImVec2(
                        viewportBoundsMin.x + (ndcSpacePos.x + 1.0f) * 0.5f * viewportWidth,
                        viewportBoundsMin.y + (1.0f - ndcSpacePos.y) * 0.5f * viewportHeight);

                    ImU32 iconColor = IM_COL32(255, 235, 120, 210); // Warm yellow
                    const char* icon = ICON_FA_LIGHTBULB;
                    ImFont* font = ImGui::GetFont();
                    float iconSize = 32.0f;
                    ImVec2 textSize = font->CalcTextSizeA(iconSize, FLT_MAX, 0.0f, icon);
                    screenPos.x -= textSize.x * 0.5f;
                    screenPos.y -= textSize.y * 0.5f;
                    drawList->AddText(font, iconSize, screenPos, iconColor, icon);
                }

                // Draw a wireframe gizmo for the selected light.
                if (selection.SelectedEntity == entity)
                {
                    // Use the light's axes in world space.
                    glm::vec3 fwd = transform.GetWorldForward();
                    glm::vec3 up = transform.GetWorldUp();
                    glm::vec3 right = transform.GetWorldRight();

                    // Match the line color to the light color in the Inspector.
                    glm::vec3 lColor = light.GetColor();
                    ImU32 lineColor = IM_COL32(
                        glm::clamp(static_cast<int>(lColor.x * 255), 0, 255),
                        glm::clamp(static_cast<int>(lColor.y * 255), 0, 255),
                        glm::clamp(static_cast<int>(lColor.z * 255), 0, 255),
                        200); // Keep the guide lines partially transparent.

                    auto type = light.GetType();
                    if (type == Pitaya::Runtime::Light::Type::Directional) // Directional light
                    {
                        float r = 1.0f;
                        DrawGizmoCircle(worldPos, right, up, r, lineColor);
                        DrawGizmoLine(worldPos, worldPos + fwd * 4.0f, lineColor, 2.0f); // Emphasize the central ray.
                        DrawGizmoLine(worldPos + right * r, worldPos + right * r + fwd * 4.0f, lineColor);  // Draw four parallel rays around the center.
                        DrawGizmoLine(worldPos - right * r, worldPos - right * r + fwd * 4.0f, lineColor);
                        DrawGizmoLine(worldPos + up * r, worldPos + up * r + fwd * 4.0f, lineColor);
                        DrawGizmoLine(worldPos - up * r, worldPos - up * r + fwd * 4.0f, lineColor);
                    }
                    else if (type == Pitaya::Runtime::Light::Type::Point) // Point light
                    {
                        float r = light.GetRadius();
                        DrawGizmoCircle(worldPos, right, up, r, lineColor);  // XY plane
                        DrawGizmoCircle(worldPos, fwd, up, r, lineColor);    // ZY plane
                        DrawGizmoCircle(worldPos, right, fwd, r, lineColor); // XZ plane
                    }
                    else if (type == Pitaya::Runtime::Light::Type::Spot) // Spotlight
                    {
                        float r = light.GetRadius();
                        float outerAngle = glm::radians(light.GetOuterAngle());
                        float coneRadius = r * glm::tan(outerAngle * 0.5f); // Compute the cone radius at the end of the light's range.
                        glm::vec3 centerFar = worldPos + fwd * r;
                        DrawGizmoCircle(centerFar, right, up, coneRadius, lineColor);   // Draw the rim at the far end of the cone.
                        DrawGizmoLine(worldPos, centerFar + right * coneRadius, lineColor); // Connect the apex to four points on the rim.
                        DrawGizmoLine(worldPos, centerFar - right * coneRadius, lineColor);
                        DrawGizmoLine(worldPos, centerFar + up * coneRadius, lineColor);
                        DrawGizmoLine(worldPos, centerFar - up * coneRadius, lineColor);
                        DrawGizmoLine(worldPos, centerFar, lineColor, 1.5f);    // Draw the central axis.
                    }
                }
            }
        }

        // Draw the transform gizmo for the selected entity.
        TransformTool currentTool = toolState.ActiveTool;
        if (selection.SelectedEntity != entt::null && currentTool != TransformTool::Select)
        {
            if (auto* selectedTransform = scene->GetECS().GetComponent<Pitaya::Runtime::Transform>(selection.SelectedEntity))
            {
                // Start with the selected entity's world matrix.
                glm::mat4 transformMatrix = selectedTransform->GetWorldMatrix();

                // Hold Left Ctrl to enable snapping.
                bool snap = ImGui::IsKeyDown(ImGuiKey_LeftCtrl);
                float snapValue = 0.5f; // Translate in 0.5 m increments.
                if (currentTool == TransformTool::Rotate) { snapValue = 45.0f; } // Rotate in 45-degree increments.
                float snapValues[3] = { snapValue, snapValue, snapValue };

                // Draw the gizmo and handle input with ImGuizmo.
                ImGuizmo::Manipulate(
                    glm::value_ptr(editorCameraView),
                    glm::value_ptr(editorCameraProjection),
                    [](TransformTool tool) -> ImGuizmo::OPERATION
                        {
                            switch (tool)
                            {
                                case TransformTool::Select:     return static_cast<ImGuizmo::OPERATION>(-1);
                                case TransformTool::Translate:  return ImGuizmo::OPERATION::TRANSLATE;
                                case TransformTool::Rotate:     return ImGuizmo::OPERATION::ROTATE;
                                case TransformTool::Scale:      return ImGuizmo::OPERATION::SCALE;
                            }
                        }(currentTool),
                    toolState.IsLocal ? ImGuizmo::MODE::LOCAL : ImGuizmo::MODE::WORLD,
                    glm::value_ptr(transformMatrix), // ImGuizmo writes the edited matrix here.
                    nullptr,
                    snap ? snapValues : nullptr);

                // Apply the gizmo edits to the entity's transform.
                if (ImGuizmo::IsUsing())
                {
                    glm::mat4 newWorldMatrix = transformMatrix;
                    glm::mat4 newLocalMatrix = newWorldMatrix; // Root entities share local and world space.

                    // Convert the edited world matrix to parent space for child entities.
                    if (scene->GetECS().HasComponent<Pitaya::Runtime::Parent>(selection.SelectedEntity))
                    {
                        if (auto* parent = scene->GetECS().GetComponent<Pitaya::Runtime::Parent>(selection.SelectedEntity))
                        {
                            if (parent->GetId() != entt::null)
                            {
                                if (auto* parentTransform = scene->GetECS().GetComponent<Pitaya::Runtime::Transform>(parent->GetId()))
                                {
                                    glm::mat4 parentWorldMatrix = parentTransform->GetWorldMatrix();
                                    newLocalMatrix = glm::inverse(parentWorldMatrix) * newWorldMatrix;  // Remove the parent's world transform.
                                }
                            }
                        }
                    }

                    // Decompose the local matrix into position, rotation and scale.
                    selectedTransform->SetLocalFromMatrix(newLocalMatrix);
                    selectedTransform->MarkDirty(); // Mark the world transform for recomputation.
                }
            }
        }   
    }
}

/*
    // Select an entity by clicking in the viewport.
    ImVec2 mousePos = ImGui::GetMousePos();     // Mouse position in screen coordinates
    ImVec2 windowPos = ImGui::GetWindowPos();   // Use the window origin to compute the viewport bounds on screen.
    ImVec2 viewportMin = ImVec2(windowPos.x + ImGui::GetWindowContentRegionMin().x,
        windowPos.y + ImGui::GetWindowContentRegionMin().y);
    ImVec2 viewportMax = ImVec2(windowPos.x + ImGui::GetWindowContentRegionMax().x,
        windowPos.y + ImGui::GetWindowContentRegionMax().y);
    ImVec2 relativeMousePos(mousePos.x - viewportMin.x, mousePos.y - viewportMin.y);    // Convert the mouse position to viewport coordinates.
    bool isLeftClicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);  // Check for a left click.
    bool isHoveringViewport = isHovered; // Use the hover state from the base panel.
    bool isGizmoHovered = ImGuizmo::IsOver();
    bool isCameraMoving = ImGui::IsKeyDown(ImGuiKey_LeftAlt); // This picking example assumes Alt controls camera rotation.
    if (isLeftClicked && isHoveringViewport && !isGizmoHovered && !isCameraMoving)
    {
        // Ignore clicks outside the viewport image.
        if (relativeMousePos.x >= 0 && relativeMousePos.y >= 0 &&
            relativeMousePos.x < (viewportMax.x - viewportMin.x) &&
            relativeMousePos.y < (viewportMax.y - viewportMin.y))
        {
            // ----------------------------------------------------
            // TODO Pick the entity at the clicked pixel.
            // entt::entity clickedEntity = GetEntityAtPixels(relativeMousePos.x, relativeMousePos.y);
            // this->SetSelectedEntity(clickedEntity);
            // ----------------------------------------------------
        }
    }
    */
