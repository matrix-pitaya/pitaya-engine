#include<Editor/GUI/Panel/InspectorPanel.h>
#include<Editor/Editor.h>
#include<Editor/GUI/Utils/InputText.h>
#include<Editor/GUI/Utils/ScriptDragDrop.h>
#include<Runtime/Common/FuncTable.h>
#include<Runtime/GameScene.h>
#include<Runtime/Component/Metadata.h>
#include<Runtime/Component/Transform.h>
#include<Runtime/Component/MeshRenderer.h>
#include<Runtime/Component/MaterialOverride.h>
#include<Runtime/Component/Camera.h>
#include<Runtime/Component/BoxCollider.h>
#include<Runtime/Component/RigidBody.h>
#include<Runtime/Component/Script.h>
#include<Runtime/Component/Light.h>

#include<entt/entt.hpp>
#include<eastl/vector.h>
#include<glm.hpp>
#include<array>
#include<cstdio>
#include<utility>
#include<cmath>
#include<limits>
#include<type_traits>
#include<gtc/type_ptr.hpp>

namespace
{
    struct ComponentItem
    {
        const char* Icon = nullptr;
        const char* Name = nullptr;
        void(*AddFunc)(entt::entity) = nullptr;
        bool(*HasFunc)(entt::entity) = nullptr;
        void(*DrawFunc)(entt::entity) = nullptr;
    };
    template<typename T>
    void AddComponentAction(entt::entity e)
    {
        if (auto* scene = Pitaya::Runtime::GetActiveScene())
        {
            if (!scene->GetECS().HasComponent<T>(e)) { scene->GetECS().AddComponent<T>(e); }
        }
    }
    template<typename T>
    bool HasComponentAction(entt::entity e)
    {
        auto* scene = Pitaya::Runtime::GetActiveScene();
        return scene && scene->GetECS().HasComponent<T>(e);
    }
    template<typename Component>
    constexpr ComponentItem MakeComponentItem(const char* icon, const char* name, void(*drawFunc)(entt::entity)) noexcept
    {
        return { icon, name, &AddComponentAction<Component>, &HasComponentAction<Component>, drawFunc };
    }

    template<typename DrawFunc>
    inline bool DrawComponentSection(const char* name, bool isRemovable, DrawFunc draw)
    {
        ImGui::PushID(name);
        ImGui::SetNextItemAllowOverlap();
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_AllowOverlap;
        if (isRemovable)
            flags |= ImGuiTreeNodeFlags_ClipLabelForTrailingButton;
        bool isOpen = ImGui::CollapsingHeader(name, flags);
        bool removeComponent = false;
        if (isRemovable)
        {
            if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) { ImGui::OpenPopup("ComponentSettings"); }

            float frameHeight = ImGui::GetFrameHeight();
            float buttonSize = frameHeight - 4.0f;
            float offsetX = ImGui::GetContentRegionMax().x - buttonSize - 6.0f;

            ImGui::SameLine(offsetX);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.0f);

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 1.0f, 1.0f, 0.1f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1.0f, 1.0f, 1.0f, 0.2f));

            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);

            if (ImGui::Button(ICON_FA_GEAR, ImVec2(buttonSize, buttonSize))) { ImGui::OpenPopup("ComponentSettings"); }

            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(3);

            if (ImGui::BeginPopup("ComponentSettings"))
            {
                if (ImGui::MenuItem(ICON_FA_TRASH_CAN " Remove Component")) { removeComponent = true; }
                ImGui::EndPopup();
            }
        }

        if (isOpen && !removeComponent)
        {
            ImGui::Indent(16.0f);
            draw();
            ImGui::Unindent(16.0f);
        }

        ImGui::PopID();
        return removeComponent;
    }

    template<typename Component, typename DrawFunc>
    inline void DrawComponentUI(entt::entity e, const char* name, DrawFunc draw)
    {
        if (auto* scene = Pitaya::Runtime::GetActiveScene())
        {
            if (auto* component = scene->GetECS().GetComponent<Component>(e))
            {
                constexpr bool removable = !std::is_same_v<Component, Pitaya::Runtime::Metadata> &&
                    !std::is_same_v<Component, Pitaya::Runtime::Transform>;
                const bool remove = DrawComponentSection(name, removable, [&] { draw(scene, component); });
                if constexpr (removable)
                {
                    if (remove) { scene->GetECS().RemoveComponent<Component>(e); }
                }
            }
        }
    }
    inline void DrawMetadataUI(entt::entity e, eastl::string& entityName)
    {
        DrawComponentUI<Pitaya::Runtime::Metadata>(e, ICON_FA_TAG " Metadata",
            [e, &entityName](Pitaya::Runtime::GameScene*, Pitaya::Runtime::Metadata* metadata)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.0f, 1.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));

                // [Checkbox] [Name Input]
                ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.08f, 0.08f, 0.08f, 1.0f));
                bool active = metadata->IsActive();
                if (ImGui::Checkbox("##Active", &active)) { metadata->SetActive(active); }

                ImGui::PopStyleColor(); 
                ImGui::SameLine(0, 8.0f); 

                entityName = metadata->GetName();
                ImGui::PushID(static_cast<int>(entt::to_integral(e)));
                ImGui::PushItemWidth(-1.0f);
                if (Pitaya::Editor::InputText("##Name", entityName)) { metadata->SetName(entityName); }
                ImGui::PopItemWidth();
                ImGui::PopID();

                ImGui::PopStyleVar(2);
            });
    }
    inline void DrawTransformUI(entt::entity e)
    {
        DrawComponentUI<Pitaya::Runtime::Transform>(e, ICON_FA_ARROWS_UP_DOWN_LEFT_RIGHT " Transform",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::Transform* transform)
            {
                constexpr const float LABEL_WIDTH = 70.0f;
                float availWidth = ImGui::GetContentRegionAvail().x;
                float fieldWidth = (availWidth - LABEL_WIDTH - 8.0f) / 3.0f;

                {   // Position 
                    glm::vec3 pos = transform->GetLocalPosition();
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Position");
                    ImGui::SameLine(LABEL_WIDTH);

                    ImGui::PushItemWidth(fieldWidth);
                    if (ImGui::DragFloat("##PosX", &pos.x, 0.1f)) { transform->SetLocalPosition(pos); }
                    ImGui::SameLine();
                    if (ImGui::DragFloat("##PosY", &pos.y, 0.1f)) { transform->SetLocalPosition(pos); }
                    ImGui::SameLine();
                    if (ImGui::DragFloat("##PosZ", &pos.z, 0.1f)) { transform->SetLocalPosition(pos); }
                    ImGui::PopItemWidth();
                }

                {   // Rotation
                    glm::vec3 rotDeg = glm::degrees(transform->GetLocalEulerAngles());
                    // Normalize -0.0f to 0.0f to avoid displaying "-0.000"
                    if (std::abs(rotDeg.x) < 0.001f) { rotDeg.x = 0.0f; }
                    if (std::abs(rotDeg.y) < 0.001f) { rotDeg.y = 0.0f; }
                    if (std::abs(rotDeg.z) < 0.001f) { rotDeg.z = 0.0f; }
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Rotation");
                    ImGui::SameLine(LABEL_WIDTH);
                    ImGui::PushItemWidth(fieldWidth);

                    bool isChanged = false;
                    if (ImGui::DragFloat("##RotX", &rotDeg.x, 0.1f)) { isChanged = true; }
                    ImGui::SameLine();
                    if (ImGui::DragFloat("##RotY", &rotDeg.y, 0.1f)) { isChanged = true; }
                    ImGui::SameLine();
                    if (ImGui::DragFloat("##RotZ", &rotDeg.z, 0.1f)) { isChanged = true; }
                    if (isChanged) { transform->SetLocalEulerAngles(glm::radians(rotDeg)); }

                    ImGui::PopItemWidth();
                }

                {   // Scale
                    glm::vec3 scale = transform->GetLocalScale();
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Scale");
                    ImGui::SameLine(LABEL_WIDTH);
                    ImGui::PushItemWidth(fieldWidth);

                    if (ImGui::DragFloat("##ScaleX", &scale.x, 0.1f, 0.001f, 1000.0f)) { transform->SetLocalScale(scale); }
                    ImGui::SameLine();
                    if (ImGui::DragFloat("##ScaleY", &scale.y, 0.1f, 0.001f, 1000.0f)) { transform->SetLocalScale(scale); }
                    ImGui::SameLine();
                    if (ImGui::DragFloat("##ScaleZ", &scale.z, 0.1f, 0.001f, 1000.0f)) { transform->SetLocalScale(scale); }
                    ImGui::PopItemWidth();
                }
            });
    }
    inline void DrawCameraUI(entt::entity e)
    {
        DrawComponentUI<Pitaya::Runtime::Camera>(e, ICON_FA_CAMERA " Camera",
            [](Pitaya::Runtime::GameScene* scene, Pitaya::Runtime::Camera* camera)
            {
                constexpr float LABEL_WIDTH = 90.0f;
                constexpr float RIGHT_PADDING = 8.0f;

                {   //Camera States
                    auto state = camera->GetCameraState();
                    bool changed = false;

                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Projection");
                    ImGui::SameLine(LABEL_WIDTH);
                    const char* projTypes[] = { "Perspective", "Orthographic" };
                    int currentType = static_cast<int>(state.Type);
                    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                    if (ImGui::Combo("##Proj", &currentType, projTypes, 2))
                    {
                        state.Type = static_cast<Pitaya::Core::CameraType>(currentType);
                        changed = true;
                    }

                    if (state.Type == Pitaya::Core::CameraType::Perspective)
                    {
                        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("FOV"); ImGui::SameLine(LABEL_WIDTH);
                        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                        if (ImGui::DragFloat("##FOV", &state.FovDegrees, 0.5f, 1.0f, 179.0f)) { changed = true; }
                    }
                    else
                    {
                        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Size"); ImGui::SameLine(LABEL_WIDTH);
                        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                        if (ImGui::DragFloat("##Size", &state.OrthoSize, 0.1f, 0.01f, 1000.0f)) { changed = true; }
                    }

                    if (changed) { camera->SetCameraState(state); }
                    ImGui::Spacing();
                }

                {   // Render Target
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Target");
                    ImGui::SameLine(LABEL_WIDTH);

                    const char* rtName = camera->GetIsRenderToMainDisplayRT() ? ICON_FA_DISPLAY " Screen Backbuffer" : ICON_FA_IMAGE " Custom RenderTarget";
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.12f, 0.12f, 1.0f));
                    ImGui::Button(rtName, ImVec2(ImGui::GetContentRegionAvail().x - RIGHT_PADDING, 0));
                    ImGui::PopStyleColor();

                    if (ImGui::BeginDragDropTarget())
                    {
                        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
                        {
                            // Pitaya::Core::GUID guid = ParseGUID((const char*)payload->Data);   
                        }
                        ImGui::EndDragDropTarget();
                    }
                    ImGui::Spacing();
                }

                {   // Culling Mask
                    uint32_t rawMask = static_cast<uint32_t>(camera->GetCullingMask());
                    const char* previewText = (rawMask == 0) ? "Custom" :
                        ((rawMask != 0) && ((rawMask & (rawMask - 1)) == 0) ?
                            Pitaya::Render::GetRenderLayerName(static_cast<Pitaya::Render::RenderLayer>(rawMask)) : "Mixed");

                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Culling Mask");
                    ImGui::SameLine(LABEL_WIDTH);

                    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                    if (ImGui::BeginCombo("##CullingMaskCombo", previewText))
                    {
                        uint32_t oldMask = rawMask;
                        bool isEmpty = (rawMask == 0);
                        if (ImGui::Checkbox("Empty", &isEmpty) && isEmpty) { rawMask = 0; }

                        ImGui::Separator();
                        ImGui::CheckboxFlags("Default", &rawMask, (uint32_t)Pitaya::Render::RenderLayer::Default);
                        ImGui::CheckboxFlags("Transparent", &rawMask, (uint32_t)Pitaya::Render::RenderLayer::Transparent);
                        ImGui::CheckboxFlags("UI", &rawMask, (uint32_t)Pitaya::Render::RenderLayer::UI);
                        ImGui::CheckboxFlags("Editor Only", &rawMask, (uint32_t)Pitaya::Render::RenderLayer::EditorOnly);

                        if (oldMask != rawMask) { camera->SetCullingMask(static_cast<Pitaya::Render::RenderLayer>(rawMask)); }
                        ImGui::EndCombo();
                    }
                    ImGui::PopItemWidth();
                }

                {   // Post Process Setting
                    ImGui::Separator();
                    ImGui::TextUnformatted("Post Process");

                    auto& setting = camera->GetPostProcessSetting();
                    int stepToRemove = -1;
                    for (uint8_t i = 0; i < setting.StepCount; ++i)
                    {
                        auto& step = setting.Steps[i];
                        ImGui::PushID(i);

                        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_DefaultOpen;
                        bool open = ImGui::TreeNodeEx("##PPNode", flags);

                        if (ImGui::BeginDragDropSource())
                        {
                            ImGui::SetDragDropPayload("PP_STEP_MOVE", &i, sizeof(uint8_t));
                            ImGui::Text("Moving %s", Pitaya::Render::GetPostProcessTypeName(step.Type));
                            ImGui::EndDragDropSource();
                        }
                        if (ImGui::BeginDragDropTarget())
                        {
                            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("PP_STEP_MOVE"))
                            {
                                uint8_t sourceIdx = *static_cast<const uint8_t*>(payload->Data);
                                if (sourceIdx != i) { setting.SwapSteps(sourceIdx, i); }
                            }
                            ImGui::EndDragDropTarget();
                        }

                        ImGui::SameLine();
                        ImGui::Text("%s  %s", ICON_FA_BARS, Pitaya::Render::GetPostProcessTypeName(step.Type));

                        float trashBtnPos = ImGui::GetContentRegionMax().x - 30.0f;
                        ImGui::SameLine(trashBtnPos);
                        if (ImGui::Button(ICON_FA_TRASH_CAN)) { stepToRemove = i; }

                        if (open)
                        {
                            if (step.Type == Pitaya::Render::PostProcessType::Bloom)
                            {
                                Pitaya::Render::BloomParams p;
                                std::memcpy(&p, step.ShaderParams.data(), sizeof(p));
                                if (ImGui::DragFloat("Threshold", &p.Threshold, 0.01f, 0.0f, 5.0f) ||
                                    ImGui::DragFloat("Intensity", &p.Intensity, 0.01f, 0.0f, 10.0f))
                                {
                                    step.SetParams(p);
                                }
                            }
                            else if (step.Type == Pitaya::Render::PostProcessType::ToneMapping)
                            {
                                Pitaya::Render::ToneMappingParams p;
                                std::memcpy(&p, step.ShaderParams.data(), sizeof(p));
                                if (ImGui::DragFloat("Exposure", &p.Exposure, 0.01f, 0.0f, 10.0f)) { step.SetParams(p); }
                            }
                            else if (step.Type == Pitaya::Render::PostProcessType::GammaCorrection)
                            {
                                Pitaya::Render::GammaCorrectionParams p;
                                std::memcpy(&p, step.ShaderParams.data(), sizeof(p));
                                if (ImGui::DragFloat("Gamma", &p.Gamma, 0.01f, 0.1f, 4.0f)) { step.SetParams(p); }
                            }
                            ImGui::TreePop();
                        }
                        ImGui::PopID();
                        ImGui::Spacing();
                    }

                    if (stepToRemove != -1) { setting.RemoveStep((uint8_t)stepToRemove); }

                    if (setting.StepCount < Pitaya::Render::PostProcessSetting::MAX_STEPS)
                    {
                        if (ImGui::Button(ICON_FA_PLUS " Add Post Effect", ImVec2(ImGui::GetContentRegionAvail().x - RIGHT_PADDING, 0))) { ImGui::OpenPopup("AddPPPopup"); }

                        if (ImGui::BeginPopup("AddPPPopup"))
                        {
                            if (ImGui::MenuItem(ICON_FA_WAND_MAGIC_SPARKLES " Bloom")) { Pitaya::Render::PostProcessStep s; s.SetParams(Pitaya::Render::BloomParams()); setting.AddStep(s); }
                            if (ImGui::MenuItem(ICON_FA_IMAGE " ToneMapping")) { Pitaya::Render::PostProcessStep s; s.SetParams(Pitaya::Render::ToneMappingParams()); setting.AddStep(s); }
                            if (ImGui::MenuItem(ICON_FA_CIRCLE_HALF_STROKE " GammaCorrection")) { Pitaya::Render::PostProcessStep s; s.SetParams(Pitaya::Render::GammaCorrectionParams()); setting.AddStep(s); }
                            ImGui::EndPopup();
                        }
                    }
                }
            });
    }
    inline void DrawLightUI(entt::entity e)
    {
        DrawComponentUI<Pitaya::Runtime::Light>(e, ICON_FA_LIGHTBULB " Light",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::Light* light)
            {
                constexpr float LABEL_WIDTH = 90.0f;
                constexpr float RIGHT_PADDING = 8.0f;

                auto DrawLabel = [](const char* text)
                    {
                        ImGui::AlignTextToFramePadding();
                        ImGui::TextUnformatted(text);
                        ImGui::SameLine(LABEL_WIDTH);
                    };

                {   // Type
                    DrawLabel("Type");
                    int currentType = static_cast<int>(light->GetType());
                    const char* typeNames[] = { "Directional", "Point", "Spot" };
                    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                    if (ImGui::Combo("##LightType", &currentType, typeNames, 3)) { light->SetType(static_cast<Pitaya::Runtime::Light::Type>(currentType)); }
                }
                
                {   // Color
                    DrawLabel("Color");
                    glm::vec3 color = light->GetColor();
                    float fieldWidth = ImGui::GetContentRegionAvail().x - RIGHT_PADDING;
                    ImVec4 imColor = ImVec4(color.x, color.y, color.z, 1.0f);
                    if (ImGui::ColorButton("##LightColorBtn", imColor, ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_HDR, ImVec2(fieldWidth, 0.0f))) { ImGui::OpenPopup("LightColorPickerPopup"); }
                    if (ImGui::BeginPopup("LightColorPickerPopup"))
                    {
                        if (ImGui::ColorPicker3("##picker", glm::value_ptr(color), ImGuiColorEditFlags_HDR | ImGuiColorEditFlags_Float)) { light->SetColor(color); }
                        ImGui::EndPopup();
                    }
                }

                {   // Intensity
                    DrawLabel("Intensity");
                    float intensity = light->GetIntensity();
                    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                    if (ImGui::DragFloat("##LightIntensity", &intensity, 0.05f, 0.0f, 1000.0f)) { light->SetIntensity(intensity); }
                }

                {   // Cast Shadow
                    DrawLabel("Cast Shadow");
                    bool castShadow = light->GetEnableCastShadow();
                    if (ImGui::Checkbox("##LightCastShadow", &castShadow)) { light->SetEnableCastShadow(castShadow); }
                }

                auto typeCheck = light->GetType();

                {   // Radius
                    if (typeCheck == Pitaya::Runtime::Light::Type::Point || typeCheck == Pitaya::Runtime::Light::Type::Spot)
                    {
                        DrawLabel("Radius");
                        float radius = light->GetRadius();
                        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                        if (ImGui::DragFloat("##LightRadius", &radius, 0.1f, 0.01f, 1000.0f)) { light->SetRadius(radius); }
                    }
                }
                
                {   // Angles
                    if (typeCheck == Pitaya::Runtime::Light::Type::Spot)
                    {
                        DrawLabel("Inner Angle");
                        float inner = light->GetInnerAngle();
                        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                        if (ImGui::DragFloat("##LightInner", &inner, 0.5f, 0.0f, light->GetOuterAngle())) { light->SetInnerAngle(inner); }

                        DrawLabel("Outer Angle");
                        float outer = light->GetOuterAngle();
                        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                        if (ImGui::DragFloat("##LightOuter", &outer, 0.5f, light->GetInnerAngle(), 180.0f)) { light->SetOuterAngle(outer); }
                    }
                }

                ImGui::Dummy(ImVec2(0.0f, 2.0f));
            });
    }
    inline void DrawMeshRendererUI(entt::entity e)
    {
        DrawComponentUI<Pitaya::Runtime::MeshRenderer>(e, ICON_FA_CUBES " Mesh Renderer",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::MeshRenderer* meshRenderer)
            {
                constexpr const float LABEL_WIDTH = 90.0f;
                constexpr const float RIGHT_PADDING = 8.0f;

                {   // Mesh切换
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Mesh");
                    ImGui::SameLine(LABEL_WIDTH);

                    char meshLabel[256] = {};
                    const auto& currentMesh = meshRenderer->GetMesh();
                    if (currentMesh)
                    {
                        std::snprintf(meshLabel, sizeof(meshLabel), "%s %s (Mesh)", ICON_FA_CUBES, "TODO 获取MeshName");
                    }
                    else
                    {
                        std::snprintf(meshLabel, sizeof(meshLabel), ICON_FA_CUBE " None (Mesh)");
                    }

                    float frameWidth = ImGui::GetContentRegionAvail().x - RIGHT_PADDING;
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2f, 0.2f, 0.2f, 1.0f));

                    ImGui::Button(meshLabel, ImVec2(frameWidth, 0));

                    ImGui::PopStyleColor(3);

                    if (ImGui::BeginDragDropTarget())
                    {
                        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
                        {
                            // TODO 
                        }
                        ImGui::EndDragDropTarget();
                    }
                    ImGui::Spacing();
                }

                {   // LayerMask
                    Pitaya::Render::RenderLayer currentLayer = meshRenderer->GetLayerMask();
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Layer");
                    ImGui::SameLine(LABEL_WIDTH);
                    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - RIGHT_PADDING);
                    if (ImGui::BeginCombo("##LayerCombo", Pitaya::Render::GetRenderLayerName(currentLayer)))
                    {
                        auto DrawLayerSelectable = [&](const char* label, Pitaya::Render::RenderLayer layerVal) 
                            {
                                bool isSelected = (currentLayer == layerVal);
                                if (ImGui::Selectable(label, isSelected)) { meshRenderer->SetLayerMask(layerVal); }
                                if (isSelected) { ImGui::SetItemDefaultFocus(); }
                            };
                        DrawLayerSelectable("Default", Pitaya::Render::RenderLayer::Default);
                        DrawLayerSelectable("Transparent", Pitaya::Render::RenderLayer::Transparent);
                        DrawLayerSelectable("UI", Pitaya::Render::RenderLayer::UI);
                        DrawLayerSelectable("Editor Only", Pitaya::Render::RenderLayer::EditorOnly);
                        ImGui::EndCombo();
                    }
                    ImGui::PopItemWidth();
                }

                {
                    // Shadow
                    ImGui::Spacing();

                    // Cast Shadows 勾选框
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Cast Shadows");
                    ImGui::SameLine(LABEL_WIDTH);

                    bool castShadow = meshRenderer->GetEnableShadowCast();
                    if (ImGui::Checkbox("##CastShadow", &castShadow))
                    {
                        meshRenderer->SetEnableShadowCast(castShadow);
                    }

                    // Receive Shadows 勾选框
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("Receive Shadows");
                    ImGui::SameLine(LABEL_WIDTH);

                    bool receiveShadow = meshRenderer->GetReceiveShadow();
                    if (ImGui::Checkbox("##ReceiveShadow", &receiveShadow))
                    {
                        meshRenderer->SetReceiveShadow(receiveShadow);
                    }

                    ImGui::Spacing();
                }
            });
    }
    inline void DrawMaterialOverrideUI(entt::entity e)
    {
        DrawComponentUI<Pitaya::Runtime::MaterialOverride>(e, ICON_FA_PAINT_ROLLER " Material Override",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::MaterialOverride* materialOverride)
            {
                constexpr float LABEL_WIDTH = 90.0f;
                auto& materials = materialOverride->GetOverrideMaterials();
                int indexToRemove = -1;
                for (size_t i = 0; i < materials.size(); ++i)
                {
                    ImGui::PushID(static_cast<int>(i));
                    ImGui::BeginGroup();

                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted(ICON_FA_GRIP_LINES);
                    ImGui::SameLine();

                    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
                    {
                        ImGui::SetDragDropPayload("MATERIAL_MOVE_PROJ", &i, sizeof(size_t));
                        ImGui::Text("Moving Element %zu", i);
                        ImGui::EndDragDropSource();
                    }
                    if (ImGui::BeginDragDropTarget())
                    {
                        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MATERIAL_MOVE_PROJ"))
                        {
                            size_t sourceIdx = *static_cast<const size_t*>(payload->Data);
                            if (sourceIdx != i) { std::swap(materials[sourceIdx], materials[i]); }
                        }
                        ImGui::EndDragDropTarget();
                    }

                    ImGui::Text("Element %zu", i);
                    ImGui::SameLine(LABEL_WIDTH);

                    float deleteBtnWidth = 30.0f;
                    float slotWidth = ImGui::GetContentRegionAvail().x - deleteBtnWidth - 5.0f;

                    const char* matName = materials[i] ? ICON_FA_FILE_IMAGE " Material Asset" : ICON_FA_FILE " None (Material)";

                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));
                    ImGui::Button(matName, ImVec2(slotWidth, 0));
                    ImGui::PopStyleColor();

                    if (ImGui::BeginDragDropTarget())
                    {
                        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
                        {
                            // TODO
                        }
                        ImGui::EndDragDropTarget();
                    }

                    ImGui::SameLine();
                    if (ImGui::Button(ICON_FA_TRASH_CAN, ImVec2(deleteBtnWidth, 0))) { indexToRemove = (int)i; }

                    ImGui::EndGroup();
                    ImGui::PopID();
                }

                if (indexToRemove != -1) { materials.erase(materials.begin() + indexToRemove); }

                if (ImGui::Button(ICON_FA_PLUS " Add Slot", ImVec2(ImGui::GetContentRegionAvail().x, 0))) { materials.emplace_back(); }
            });
    }
    inline void DrawPhysicsFieldLabel(const char* label)
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine(116.0f);
    }
    inline bool DrawPhysicsFloat(const char* label, float& value, float speed, float minimum, float maximum)
    {
        DrawPhysicsFieldLabel(label);
        ImGui::PushID(label);
        ImGui::SetNextItemWidth(-8.0f);
        const bool changed = ImGui::DragFloat("##Value", &value, speed, minimum, maximum, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::PopID();
        return changed && std::isfinite(value);
    }
    inline bool DrawPhysicsVector(const char* label, glm::vec3& value, float speed)
    {
        DrawPhysicsFieldLabel(label);
        ImGui::PushID(label);
        ImGui::SetNextItemWidth(-8.0f);
        const bool changed = ImGui::DragFloat3("##Value", glm::value_ptr(value), speed);
        ImGui::PopID();
        return changed && std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
    }
    inline bool DrawPhysicsAxisLocks(const char* label, glm::bvec3& locks)
    {
        DrawPhysicsFieldLabel(label);
        ImGui::PushID(label);
        bool changed = ImGui::Checkbox("X", &locks.x);
        ImGui::SameLine();
        changed |= ImGui::Checkbox("Y", &locks.y);
        ImGui::SameLine();
        changed |= ImGui::Checkbox("Z", &locks.z);
        ImGui::PopID();
        return changed;
    }
    inline void DrawBoxColliderUI(entt::entity e)
    {
        DrawComponentUI<Pitaya::Runtime::BoxCollider>(e, ICON_FA_BOX " Box Collider",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::BoxCollider* collider)
            {
                glm::vec3 center = collider->GetCenter();
                if (DrawPhysicsVector("Center", center, 0.1f)) { collider->SetCenter(center); }

                glm::vec3 size = collider->GetHalfExtents() * 2.0f;
                if (DrawPhysicsVector("Size", size, 0.1f))
                {
                    const glm::vec3 halfExtents = size * 0.5f;
                    if (halfExtents.x > 0.0f && halfExtents.y > 0.0f && halfExtents.z > 0.0f)
                        collider->SetHalfExtents(halfExtents);
                }
            });
    }
    inline void DrawRigidbodyUI(entt::entity e)
    {
        DrawComponentUI<Pitaya::Runtime::RigidBody>(e, ICON_FA_WEIGHT_HANGING " RigidBody",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::RigidBody* rigidBody)
            {
                constexpr std::array bodyTypes{
                    Pitaya::Physics::RigidBodyType::Static,
                    Pitaya::Physics::RigidBodyType::Kinematic,
                    Pitaya::Physics::RigidBodyType::Dynamic
                };
                DrawPhysicsFieldLabel("Body Type");
                ImGui::SetNextItemWidth(-8.0f);
                if (ImGui::BeginCombo("##BodyTypeCombo", Pitaya::Physics::GetRigidBodyTypeName(rigidBody->GetType())))
                {
                    for (const auto type : bodyTypes)
                    {
                        const bool selected = rigidBody->GetType() == type;
                        if (ImGui::Selectable(Pitaya::Physics::GetRigidBodyTypeName(type), selected)) { rigidBody->SetType(type); }
                        if (selected) { ImGui::SetItemDefaultFocus(); }
                    }
                    ImGui::EndCombo();
                }

                if (rigidBody->GetType() == Pitaya::Physics::RigidBodyType::Dynamic)
                {
                    float mass = rigidBody->GetMass();
                    if (DrawPhysicsFloat("Mass", mass, 0.05f, std::numeric_limits<float>::min(), std::numeric_limits<float>::max()))
                        rigidBody->SetMass(mass);

                    bool useGravity = rigidBody->GetUseGravity();
                    DrawPhysicsFieldLabel("Use Gravity");
                    if (ImGui::Checkbox("##UseGravity", &useGravity)) { rigidBody->SetUseGravity(useGravity); }

                    float linearDamping = rigidBody->GetLinearDamping();
                    if (DrawPhysicsFloat("Linear Damping", linearDamping, 0.01f, 0.0f, 1.0f))
                        rigidBody->SetLinearDamping(linearDamping);

                    float angularDamping = rigidBody->GetAngularDamping();
                    if (DrawPhysicsFloat("Angular Damping", angularDamping, 0.01f, 0.0f, 1.0f))
                        rigidBody->SetAngularDamping(angularDamping);

                    if (ImGui::TreeNode("Constraints"))
                    {
                        glm::bvec3 lockPosition = rigidBody->GetLockPosition();
                        if (DrawPhysicsAxisLocks("Lock Position", lockPosition)) { rigidBody->SetLockPosition(lockPosition); }
                        glm::bvec3 lockRotation = rigidBody->GetLockRotation();
                        if (DrawPhysicsAxisLocks("Lock Rotation", lockRotation)) { rigidBody->SetLockRotation(lockRotation); }
                        ImGui::TreePop();
                    }
                    if (ImGui::TreeNode("Initial Velocity"))
                    {
                        glm::vec3 linearVelocity = rigidBody->GetInitialLinearVelocity();
                        if (DrawPhysicsVector("Linear", linearVelocity, 0.1f)) { rigidBody->SetInitialLinearVelocity(linearVelocity); }

                        glm::vec3 angularVelocity = glm::degrees(rigidBody->GetInitialAngularVelocity());
                        if (DrawPhysicsVector("Angular (deg/s)", angularVelocity, 1.0f))
                            rigidBody->SetInitialAngularVelocity(glm::radians(angularVelocity));
                        ImGui::TreePop();
                    }
                }

                ImGui::SeparatorText("Collision Response");
                float friction = rigidBody->GetFriction();
                if (DrawPhysicsFloat("Friction", friction, 0.01f, 0.0f, std::numeric_limits<float>::max()))
                    rigidBody->SetFriction(friction);

                float restitution = rigidBody->GetRestitution();
                if (DrawPhysicsFloat("Restitution", restitution, 0.01f, 0.0f, 1.0f))
                    rigidBody->SetRestitution(restitution);
            });
    }
    inline const char* GetScriptLabel(const eastl::vector<Pitaya::Editor::ScriptRegistry::ScriptInfo>& scripts, size_t index)
    {
        const auto& script = scripts[index];
        // The registry groups equal short names together.
        if ((index > 0 && scripts[index - 1].Name == script.Name) ||
            (index + 1 < scripts.size() && scripts[index + 1].Name == script.Name))
            return script.FullName.c_str();

        return script.Name.c_str();
    }
    inline void DrawAddScriptItems(entt::entity entity, const char* search, ImGuiTextBuffer& label)
    {
        if (auto* scene = Pitaya::Runtime::GetActiveScene())
        {
            const auto& scripts = Pitaya::Editor::Editor::Instance().GetScriptRegistry().GetScripts();
            const bool showAll = search[0] == '\0' || ImStricmp(search, "Script") == 0;
            if (scripts.empty() && showAll)
            {
                ImGui::SeparatorText("Scripts");
                ImGui::TextDisabled("No compiled scripts found");
                return;
            }

            bool showHeader = true;
            for (size_t i = 0; i < scripts.size(); ++i)
            {
                const auto& script = scripts[i];
                if (!showAll && !ImStristr(script.FullName.c_str(), nullptr, search, nullptr))
                    continue;

                if (showHeader)
                {
                    ImGui::SeparatorText("Scripts");
                    showHeader = false;
                }

                label.resize(0);
                label.appendf(ICON_FA_FILE_CODE "  %s", GetScriptLabel(scripts, i));
                if (ImGui::Selectable(label.c_str()))
                {
                    Pitaya::Editor::AttachScript(scene, entity, script.FullName);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SetItemTooltip("%s", script.FullName.c_str());
            }
        }
    }
    inline void DrawScriptUI(Pitaya::Runtime::GameScene* scene, entt::entity entity, ImGuiTextBuffer& header)
    {
        if (auto* attached = scene->GetECS().GetComponent<Pitaya::Runtime::Script>(entity))
        {
            const auto& scripts = Pitaya::Editor::Editor::Instance().GetScriptRegistry().GetScripts();
            for (size_t index = 0; index < attached->GetScriptCount(); ++index)
            {
                const auto typeName = attached->GetScriptTypeName(index);
                size_t selected = 0;
                while (selected < scripts.size() && scripts[selected].FullName != typeName)
                    ++selected;

                const bool missing = selected == scripts.size();
                const char* preview = missing ? typeName.data() : GetScriptLabel(scripts, selected);
                size_t ordinal = 1;
                for (size_t i = 0; i < index; ++i)
                {
                    if (attached->GetScriptTypeName(i) == typeName)
                        ++ordinal;
                }

                // The visible number may change after removal. Keep widget state with the binding.
                const auto id = attached->GetScriptId(index);
                ImGui::PushID(static_cast<int>(ImHashData(&id, sizeof(id))));
                header.resize(0);
                if (ordinal == 1)
                    header.appendf(ICON_FA_FILE_CODE "  %s (Script)###Script", preview);
                else
                    header.appendf(ICON_FA_FILE_CODE "  %s (Script) #%zu###Script", preview, ordinal);

                const bool remove = DrawComponentSection(header.c_str(), true, [&]
                    {
                        ImGui::AlignTextToFramePadding();
                        ImGui::TextUnformatted("Type");
                        ImGui::SameLine();
                        ImGui::SetNextItemWidth(-1.0f);
                        if (ImGui::BeginCombo("##Type", preview))
                        {
                            if (scripts.empty()) { ImGui::TextDisabled("No compiled scripts found"); }
                            for (size_t i = 0; i < scripts.size(); ++i)
                            {
                                if (ImGui::Selectable(GetScriptLabel(scripts, i), i == selected))
                                    attached->SetScriptTypeName(scripts[i].FullName, index);
                                ImGui::SetItemTooltip("%s", scripts[i].FullName.c_str());
                                if (i == selected) { ImGui::SetItemDefaultFocus(); }
                            }
                            ImGui::EndCombo();
                        }
                        if (missing)
                            ImGui::TextDisabled("Missing script. Check the last build.");
                    });
                ImGui::PopID();

                if (remove)
                {
                    attached->RemoveScript(index);
                    if (attached->GetScriptCount() == 0)
                        scene->GetECS().RemoveComponent<Pitaya::Runtime::Script>(entity);
                    break;
                }
            }
        }
    }
    inline constexpr const auto ComponentItems = std::to_array<ComponentItem>({
        MakeComponentItem<Pitaya::Runtime::Light>(ICON_FA_LIGHTBULB, "Light", &DrawLightUI),
        MakeComponentItem<Pitaya::Runtime::Camera>(ICON_FA_CAMERA, "Camera", &DrawCameraUI),
        MakeComponentItem<Pitaya::Runtime::MeshRenderer>(ICON_FA_CUBES, "Mesh Renderer", &DrawMeshRendererUI),
        MakeComponentItem<Pitaya::Runtime::MaterialOverride>(ICON_FA_PAINT_ROLLER, "Material Override", &DrawMaterialOverrideUI),
        MakeComponentItem<Pitaya::Runtime::BoxCollider>(ICON_FA_BOX, "Box Collider", &DrawBoxColliderUI),
        MakeComponentItem<Pitaya::Runtime::RigidBody>(ICON_FA_WEIGHT_HANGING, "Rigidbody", &DrawRigidbodyUI)
    });
}

void Pitaya::Editor::InspectorPanel::OnImGuiRender()
{
    switch (Pitaya::Editor::Editor::Instance().GetGUI().GetContext().Selection.Type)
    {
        case Pitaya::Editor::GUI::Context::Selection::Type::Entity:  DrawEntity(); break;
        case Pitaya::Editor::GUI::Context::Selection::Type::File:    DrawFile();   break;
    }
}
void Pitaya::Editor::InspectorPanel::DrawEntity()
{
    entt::entity entity = Pitaya::Editor::Editor::Instance().GetGUI().GetContext().Selection.SelectedEntity;
    auto* scene = Pitaya::Runtime::GetActiveScene();
    if (!scene || entity == entt::null || !scene->GetECS().HasComponent<Pitaya::Runtime::Metadata>(entity))
        return;

    // Accept drops anywhere in the Inspector, including the empty space below Add Component.
    if (ImGui::BeginDragDropTargetCustom(ImGui::GetCurrentWindow()->InnerRect, ImGui::GetID("##ScriptDrop")))
    {
        ScriptDragDrop::Accept(Editor::Instance().GetScriptRegistry(), scene, entity);
        ImGui::EndDragDropTarget();
    }

    DrawMetadataUI(entity, entityName);
    DrawTransformUI(entity);
    for (const auto& item : ComponentItems)
        item.DrawFunc(entity);
    DrawScriptUI(scene, entity, scriptLabel);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button(ICON_FA_PLUS " Add Component", ImVec2(-1, 0)))
    {
        ImVec2 buttonMin = ImGui::GetItemRectMin();
        ImVec2 buttonSize = ImGui::GetItemRectSize();
        ImGui::SetNextWindowPos(ImVec2(buttonMin.x, buttonMin.y + buttonSize.y));
        ImGui::SetNextWindowSize(ImVec2(buttonSize.x, 0));

        ImGui::OpenPopup("AddComponentPopup");
    }

    if (ImGui::BeginPopup("AddComponentPopup", ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize))
    {
        static char InputBuffer[256] = {};
        if (ImGui::IsWindowAppearing())
        {
            InputBuffer[0] = '\0';
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::PushItemWidth(-1);
        ImGui::InputTextWithHint("##Search", ICON_FA_MAGNIFYING_GLASS " Search...", InputBuffer, sizeof(InputBuffer));
        ImGui::PopItemWidth();
        ImGui::Spacing();

        ImGui::BeginChild("ComponentList", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 10.0f), true);
        for (const auto& item : ComponentItems)
        {
            if (InputBuffer[0] == '\0' || ImStristr(item.Name, nullptr, InputBuffer, nullptr))
            {
                bool hasComp = item.HasFunc(entity);
                if (hasComp) { ImGui::BeginDisabled(); }
                char labelBuf[512] = {};
                std::snprintf(labelBuf, sizeof(labelBuf), "%s  %s", item.Icon, item.Name);
                if (ImGui::Selectable(labelBuf))
                {
                    item.AddFunc(entity);
                    ImGui::CloseCurrentPopup();
                }
                if (hasComp) { ImGui::EndDisabled(); }
            }
        }

        DrawAddScriptItems(entity, InputBuffer, scriptLabel);
        ImGui::EndChild();
        ImGui::EndPopup();
    }
}
void Pitaya::Editor::InspectorPanel::DrawFile()
{
    //TODO 显示文件信息
}
