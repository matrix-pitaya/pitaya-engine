#include<Editor/GUI/Panel/InspectorPanel.h>
#include<Editor/Editor.h>
#include<Editor/GUI/Utils/InputText.h>
#include<Editor/GUI/Utils/Layout.h>
#include<Editor/GUI/Utils/ScriptDragDrop.h>
#include<Editor/GUI/Utils/AssetDragDrop.h>
#include<Asset/Common/AssetRef.h>
#include<IO/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>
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
        void(*DrawFunc)(entt::entity, Pitaya::Editor::InspectorPanel::AssetLabels&) = nullptr;
    };
    template<typename T>
    void AddComponentAction(entt::entity e)
    {
        if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
        {
            if (!scene->GetECS().HasComponent<T>(e)) { scene->GetECS().AddComponent<T>(e); }
        }
    }
    template<typename T>
    bool HasComponentAction(entt::entity e)
    {
        const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion();
        return scene && scene->GetECS().HasComponent<T>(e);
    }
    template<typename Component>
    constexpr ComponentItem MakeComponentItem(const char* icon, const char* name,
        void(*drawFunc)(entt::entity, Pitaya::Editor::InspectorPanel::AssetLabels&)) noexcept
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
        if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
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
    inline void DrawPropertyLabel(const char* label, float minWidth = 0.0f)
    {
        const float fontSize = ImGui::GetFontSize();
        Pitaya::Editor::DrawFieldLabel(label, (minWidth > 0.0f ? minWidth : fontSize * 6.0f) + 8.0f, fontSize * 6.25f);
    }
    inline bool DrawFloatField(const char* label, float& value, float speed, float minimum, float maximum, ImGuiSliderFlags flags = 0)
    {
        DrawPropertyLabel(label, ImGui::GetFontSize() * 4.0f);
        ImGui::PushID(label);
        ImGui::SetNextItemWidth(-8.0f);
        const bool changed = ImGui::DragFloat("##Value", &value, speed, minimum, maximum, "%.3f", flags);
        ImGui::PopID();
        return changed && std::isfinite(value);
    }
    inline bool DrawVectorField(const char* label, glm::vec3& value, float speed, float minimum = 0.0f, float maximum = 0.0f)
    {
        const auto& style = ImGui::GetStyle();
        const float fieldWidth = ImGui::CalcTextSize("-0.000").x + style.FramePadding.x * 2.0f;
        const float rowWidth = fieldWidth * 3.0f + style.ItemInnerSpacing.x * 2.0f;
        DrawPropertyLabel(label, rowWidth);

        ImGui::PushID(label);
        bool changed = false;
        if (ImGui::GetContentRegionAvail().x >= rowWidth + 8.0f)
        {
            ImGui::SetNextItemWidth(-8.0f);
            changed = ImGui::DragFloat3("##Value", glm::value_ptr(value), speed, minimum, maximum);
        }
        else
        {
            constexpr const char* axes[] = { "X", "Y", "Z" };
            for (int i = 0; i < 3; ++i)
            {
                ImGui::SetNextItemWidth(-8.0f - style.ItemInnerSpacing.x - ImGui::CalcTextSize(axes[i]).x);
                changed |= ImGui::DragFloat(axes[i], &value[i], speed, minimum, maximum);
            }
        }
        ImGui::PopID();
        return changed && std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
    }
    inline void DrawTransformUI(entt::entity e)
    {
        DrawComponentUI<Pitaya::Runtime::Transform>(e, ICON_FA_ARROWS_UP_DOWN_LEFT_RIGHT " Transform",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::Transform* transform)
            {
                glm::vec3 pos = transform->GetLocalPosition();
                if (DrawVectorField("Position", pos, 0.1f)) { transform->SetLocalPosition(pos); }

                glm::vec3 rotDeg = glm::degrees(transform->GetLocalEulerAngles());
                // Normalize -0.0f to 0.0f to avoid displaying "-0.000".
                if (std::abs(rotDeg.x) < 0.001f) { rotDeg.x = 0.0f; }
                if (std::abs(rotDeg.y) < 0.001f) { rotDeg.y = 0.0f; }
                if (std::abs(rotDeg.z) < 0.001f) { rotDeg.z = 0.0f; }
                if (DrawVectorField("Rotation", rotDeg, 0.1f)) { transform->SetLocalEulerAngles(glm::radians(rotDeg)); }

                glm::vec3 scale = transform->GetLocalScale();
                if (DrawVectorField("Scale", scale, 0.1f, 0.001f, 1000.0f)) { transform->SetLocalScale(scale); }
            });
    }
    template<AssetType T, typename Change>
    void DrawAssetField(const Pitaya::Asset::AssetRef<T>& asset, Pitaya::Editor::InspectorPanel::AssetLabel& label,
        const char* empty, float width, Change change)
    {
        // Keep path conversion out of the draw loop until the binding or source changes.
        if (label.Id != asset.GetGUID() || label.Revision != asset.GetRevision())
        {
            label.Id = asset.GetGUID();
            label.Revision = asset.GetRevision();
            label.Path.clear();
            std::filesystem::path path;
            if (asset && Pitaya::Asset::GetAssetPathByGUID(label.Id, path))
            {
                const auto utf8 = path.generic_u8string();
                label.Path.assign(reinterpret_cast<const char*>(utf8.data()), utf8.size());
            }
            else if (asset)
            {
                if (label.Id == Pitaya::Asset::Mesh::Cube) { label.Path = "Built-in/Cube"; }
                else if (label.Id == Pitaya::Asset::Mesh::Sphere) { label.Path = "Built-in/Sphere"; }
                else if (label.Id == Pitaya::Asset::Mesh::Panel) { label.Path = "Built-in/Panel"; }
                else if (label.Id == Pitaya::Asset::Material::PBR) { label.Path = "Built-in/PBR"; }
                else if (label.Id == Pitaya::Asset::Shader::PBRStatic) { label.Path = "Built-in/PBR Static"; }
                else if (label.Id == Pitaya::Asset::Shader::PBRSkinned) { label.Path = "Built-in/PBR Skinned"; }
                else if (label.Id == Pitaya::Asset::Texture::White) { label.Path = "Built-in/White"; }
                else if (label.Id == Pitaya::Asset::Texture::Black) { label.Path = "Built-in/Black"; }
                else if (label.Id == Pitaya::Asset::Texture::FlatNormal) { label.Path = "Built-in/Flat Normal"; }
                else { label.Path = label.Id.ToString(); }
            }
        }

        const auto& style = ImGui::GetStyle();
        const float height = ImGui::GetFrameHeight();
        const float fieldWidth = std::max(1.0f, width - (asset ? height + style.ItemInnerSpacing.x : 0.0f));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.12f, 0.12f, 1.0f));
        ImGui::Button("##Asset", ImVec2(fieldWidth, height));
        ImGui::PopStyleColor();

        const char* state = "Loaded";
        const char* icon = ICON_FA_CIRCLE_CHECK;
        ImU32 color = IM_COL32(124, 202, 162, 255);
        if (asset.GetState() == Pitaya::Asset::AssetStatus::Loading)
        {
            state = asset.IsReady() ? "Reloading" : "Loading";
            icon = ICON_FA_ARROWS_ROTATE;
            color = IM_COL32(232, 180, 79, 255);
        }
        else if (asset.GetState() == Pitaya::Asset::AssetStatus::Failed)
        {
            state = asset.IsReady() ? "Reload failed. Using the previous version." : "Load failed";
            icon = ICON_FA_CIRCLE_EXCLAMATION;
            color = IM_COL32(255, 118, 94, 255);
        }
        const char* name = empty;
        const auto end = ImGui::GetItemRectMax();
        auto pos = ImGui::GetItemRectMin();
        pos.x += style.FramePadding.x;
        pos.y += style.FramePadding.y;
        auto* draw = ImGui::GetWindowDrawList();
        if (asset)
        {
            const auto slash = label.Path.find_last_of('/');
            name = label.Path.c_str() + (slash == eastl::string::npos ? 0 : slash + 1);
            if (pos.x + ImGui::GetFontSize() < end.x)
                draw->AddText(pos, color, icon);
            pos.x += ImGui::GetFontSize() + style.ItemInnerSpacing.x;
        }
        if (pos.x < end.x - style.FramePadding.x)
            ImGui::RenderTextEllipsis(draw, pos, end, end.x - style.FramePadding.x, name, name + std::strlen(name), nullptr);
        const auto dropped = Pitaya::Editor::AssetDragDrop::Accept<T>();
        if (asset && ImGui::BeginItemTooltip())
        {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 32.0f);
            ImGui::TextUnformatted(label.Path.c_str());
            ImGui::TextDisabled("%s", state);
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        if (asset)
        {
            ImGui::SameLine(0, style.ItemInnerSpacing.x);
            if (ImGui::Button(ICON_FA_XMARK "##ClearAsset", ImVec2(height, height)))
                change(Pitaya::Core::GUID{});
            Pitaya::Editor::ShowItemTooltip("Clear assignment");
        }
        if (dropped)
        {
            // Moving a source and its metadata preserves the ID and may reuse the same revision.
            label.Id = {};
            change(dropped);
        }
    }
    inline void DrawCameraUI(entt::entity e, Pitaya::Editor::InspectorPanel::AssetLabels& labels)
    {
        DrawComponentUI<Pitaya::Runtime::Camera>(e, ICON_FA_CAMERA " Camera",
            [&labels](Pitaya::Runtime::GameScene* scene, Pitaya::Runtime::Camera* camera)
            {
                {   //Camera States
                    auto state = camera->GetCameraState();
                    bool changed = false;

                    DrawPropertyLabel("Projection");
                    const char* projTypes[] = { "Perspective", "Orthographic" };
                    int currentType = static_cast<int>(state.Type);
                    ImGui::SetNextItemWidth(-8.0f);
                    if (ImGui::Combo("##Proj", &currentType, projTypes, 2))
                    {
                        state.Type = static_cast<Pitaya::Core::CameraType>(currentType);
                        changed = true;
                    }

                    if (state.Type == Pitaya::Core::CameraType::Perspective)
                    {
                        DrawPropertyLabel("FOV");
                        ImGui::SetNextItemWidth(-8.0f);
                        if (ImGui::DragFloat("##FOV", &state.FovDegrees, 0.5f, 1.0f, 179.0f)) { changed = true; }
                    }
                    else
                    {
                        DrawPropertyLabel("Size");
                        ImGui::SetNextItemWidth(-8.0f);
                        if (ImGui::DragFloat("##Size", &state.OrthoSize, 0.1f, 0.01f, 1000.0f)) { changed = true; }
                    }

                    if (changed) { camera->SetCameraState(state); }
                    ImGui::Spacing();
                }

                {   // Render Target
                    DrawPropertyLabel("Target", ImGui::GetFontSize() * 9.0f);

                    DrawAssetField(camera->GetRenderTarget(), labels.Target, ICON_FA_DISPLAY " Screen Backbuffer",
                        ImGui::GetContentRegionAvail().x - 8.0f, [camera](const Pitaya::Core::GUID& id)
                        {
                            if (id) { camera->SetRenderTarget(id); }
                            else { camera->MarkRenderToMainDisplayRT(); }
                        });
                    ImGui::Spacing();
                }

                {   // Culling Mask
                    uint32_t rawMask = static_cast<uint32_t>(camera->GetCullingMask());
                    const char* previewText = (rawMask == 0) ? "Custom" :
                        ((rawMask != 0) && ((rawMask & (rawMask - 1)) == 0) ?
                            Pitaya::Render::GetRenderLayerName(static_cast<Pitaya::Render::RenderLayer>(rawMask)) : "Mixed");

                    DrawPropertyLabel("Culling Mask");

                    ImGui::SetNextItemWidth(-8.0f);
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
                }

                {   // Post Process Setting
                    ImGui::Separator();
                    ImGui::TextUnformatted("Post Process");

                    auto& setting = camera->GetPostProcessSetting();
                    const size_t count = setting.Steps.size();
                    size_t stepToRemove = count;
                    size_t dragSource = count;
                    size_t dragTarget = count;
                    for (size_t i = 0; i < count; ++i)
                    {
                        auto& step = setting.Steps[i];
                        ImGui::PushID(static_cast<int>(i));

                        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_ClipLabelForTrailingButton;
                        const char* stepName = Pitaya::Render::GetPostProcessTypeName(step.Type);
                        const bool open = ImGui::TreeNodeEx("##PPNode", flags, ICON_FA_BARS "  %s", stepName);
                        ImGui::SetItemTooltip("%s", stepName);

                        if (ImGui::BeginDragDropSource())
                        {
                            ImGui::SetDragDropPayload("PP_STEP_MOVE", &i, sizeof(i));
                            ImGui::Text("Moving %s", stepName);
                            ImGui::EndDragDropSource();
                        }
                        if (ImGui::BeginDragDropTarget())
                        {
                            if (const auto* payload = ImGui::AcceptDragDropPayload("PP_STEP_MOVE"); payload && payload->DataSize == sizeof(i))
                            {
                                std::memcpy(&dragSource, payload->Data, sizeof(dragSource));
                                dragTarget = i;
                            }
                            ImGui::EndDragDropTarget();
                        }

                        const float buttonSize = ImGui::GetFrameHeight() - 4.0f;
                        ImGui::SameLine(ImGui::GetContentRegionMax().x - buttonSize - 2.0f);
                        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.0f);
                        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
                        if (ImGui::Button(ICON_FA_TRASH_CAN, ImVec2(buttonSize, buttonSize))) { stepToRemove = i; }
                        ImGui::PopStyleVar();
                        if (open)
                        {
                            if (step.Type == Pitaya::Render::PostProcessType::Bloom)
                            {
                                Pitaya::Render::BloomParams p;
                                std::memcpy(&p, step.ShaderParams.data(), sizeof(p));
                                bool changed = DrawFloatField("Threshold", p.Threshold, 0.01f, 0.0f, 5.0f);
                                changed |= DrawFloatField("Intensity", p.Intensity, 0.01f, 0.0f, 10.0f);
                                if (changed)
                                {
                                    step.SetParams(p);
                                }
                            }
                            else if (step.Type == Pitaya::Render::PostProcessType::ToneMapping)
                            {
                                Pitaya::Render::ToneMappingParams p;
                                std::memcpy(&p, step.ShaderParams.data(), sizeof(p));
                                if (DrawFloatField("Exposure", p.Exposure, 0.01f, 0.0f, 10.0f)) { step.SetParams(p); }
                            }
                            else if (step.Type == Pitaya::Render::PostProcessType::GammaCorrection)
                            {
                                Pitaya::Render::GammaCorrectionParams p;
                                std::memcpy(&p, step.ShaderParams.data(), sizeof(p));
                                if (DrawFloatField("Gamma", p.Gamma, 0.01f, 0.1f, 4.0f)) { step.SetParams(p); }
                            }
                            ImGui::TreePop();
                        }
                        ImGui::PopID();
                        ImGui::Spacing();
                    }

                    if (stepToRemove < count)
                        setting.RemoveStep(stepToRemove);
                    else if (dragSource < count && dragSource != dragTarget)
                        setting.SwapSteps(dragSource, dragTarget);

                    if (ImGui::Button(ICON_FA_PLUS " Add Post Effect", ImVec2(std::max(1.0f, ImGui::GetContentRegionAvail().x - 8.0f), 0))) { ImGui::OpenPopup("AddPPPopup"); }

                    if (ImGui::BeginPopup("AddPPPopup"))
                    {
                        if (ImGui::MenuItem(ICON_FA_WAND_MAGIC_SPARKLES " Bloom")) { Pitaya::Render::PostProcessStep s; s.SetParams(Pitaya::Render::BloomParams()); setting.AddStep(s); }
                        if (ImGui::MenuItem(ICON_FA_IMAGE " ToneMapping")) { Pitaya::Render::PostProcessStep s; s.SetParams(Pitaya::Render::ToneMappingParams()); setting.AddStep(s); }
                        if (ImGui::MenuItem(ICON_FA_CIRCLE_HALF_STROKE " GammaCorrection")) { Pitaya::Render::PostProcessStep s; s.SetParams(Pitaya::Render::GammaCorrectionParams()); setting.AddStep(s); }
                        ImGui::EndPopup();
                    }
                }
            });
    }
    inline void DrawLightUI(entt::entity e, Pitaya::Editor::InspectorPanel::AssetLabels&)
    {
        DrawComponentUI<Pitaya::Runtime::Light>(e, ICON_FA_LIGHTBULB " Light",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::Light* light)
            {
                {   // Type
                    DrawPropertyLabel("Type");
                    int currentType = static_cast<int>(light->GetType());
                    const char* typeNames[] = { "Directional", "Point", "Spot" };
                    ImGui::SetNextItemWidth(-8.0f);
                    if (ImGui::Combo("##LightType", &currentType, typeNames, 3)) { light->SetType(static_cast<Pitaya::Runtime::Light::Type>(currentType)); }
                }
                
                {   // Color
                    DrawPropertyLabel("Color");
                    glm::vec3 color = light->GetColor();
                    float fieldWidth = std::max(1.0f, ImGui::GetContentRegionAvail().x - 8.0f);
                    ImVec4 imColor = ImVec4(color.x, color.y, color.z, 1.0f);
                    if (ImGui::ColorButton("##LightColorBtn", imColor, ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_HDR, ImVec2(fieldWidth, 0.0f))) { ImGui::OpenPopup("LightColorPickerPopup"); }
                    if (ImGui::BeginPopup("LightColorPickerPopup"))
                    {
                        if (ImGui::ColorPicker3("##picker", glm::value_ptr(color), ImGuiColorEditFlags_HDR | ImGuiColorEditFlags_Float)) { light->SetColor(color); }
                        ImGui::EndPopup();
                    }
                }

                {   // Intensity
                    DrawPropertyLabel("Intensity");
                    float intensity = light->GetIntensity();
                    ImGui::SetNextItemWidth(-8.0f);
                    if (ImGui::DragFloat("##LightIntensity", &intensity, 0.05f, 0.0f, 1000.0f)) { light->SetIntensity(intensity); }
                }

                {   // Cast Shadow
                    DrawPropertyLabel("Cast Shadow", ImGui::GetFrameHeight());
                    bool castShadow = light->GetEnableCastShadow();
                    if (ImGui::Checkbox("##LightCastShadow", &castShadow)) { light->SetEnableCastShadow(castShadow); }
                }

                auto typeCheck = light->GetType();

                {   // Radius
                    if (typeCheck == Pitaya::Runtime::Light::Type::Point || typeCheck == Pitaya::Runtime::Light::Type::Spot)
                    {
                        DrawPropertyLabel("Radius");
                        float radius = light->GetRadius();
                        ImGui::SetNextItemWidth(-8.0f);
                        if (ImGui::DragFloat("##LightRadius", &radius, 0.1f, 0.01f, 1000.0f)) { light->SetRadius(radius); }
                    }
                }
                
                {   // Angles
                    if (typeCheck == Pitaya::Runtime::Light::Type::Spot)
                    {
                        DrawPropertyLabel("Inner Angle");
                        float inner = light->GetInnerAngle();
                        ImGui::SetNextItemWidth(-8.0f);
                        if (ImGui::DragFloat("##LightInner", &inner, 0.5f, 0.0f, light->GetOuterAngle())) { light->SetInnerAngle(inner); }

                        DrawPropertyLabel("Outer Angle");
                        float outer = light->GetOuterAngle();
                        ImGui::SetNextItemWidth(-8.0f);
                        if (ImGui::DragFloat("##LightOuter", &outer, 0.5f, light->GetInnerAngle(), 180.0f)) { light->SetOuterAngle(outer); }
                    }
                }

                ImGui::Dummy(ImVec2(0.0f, 2.0f));
            });
    }
    inline void DrawMeshRendererUI(entt::entity e, Pitaya::Editor::InspectorPanel::AssetLabels& labels)
    {
        DrawComponentUI<Pitaya::Runtime::MeshRenderer>(e, ICON_FA_CUBES " Mesh Renderer",
            [&labels](Pitaya::Runtime::GameScene*, Pitaya::Runtime::MeshRenderer* meshRenderer)
            {
                {   // Switch meshes.
                    DrawPropertyLabel("Mesh", ImGui::GetFontSize() * 9.0f);

                    DrawAssetField(meshRenderer->GetMesh(), labels.Mesh, ICON_FA_CUBE " None (Mesh)",
                        ImGui::GetContentRegionAvail().x - 8.0f, [meshRenderer](const Pitaya::Core::GUID& id) { meshRenderer->LoadMesh(id); });
                    ImGui::Spacing();
                }

                {   // LayerMask
                    Pitaya::Render::RenderLayer currentLayer = meshRenderer->GetLayerMask();
                    DrawPropertyLabel("Layer");
                    ImGui::SetNextItemWidth(-8.0f);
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
                }

                {
                    // Shadow
                    ImGui::Spacing();

                    // Cast Shadows checkbox
                    DrawPropertyLabel("Cast Shadows", ImGui::GetFrameHeight());

                    bool castShadow = meshRenderer->GetEnableShadowCast();
                    if (ImGui::Checkbox("##CastShadow", &castShadow))
                    {
                        meshRenderer->SetEnableShadowCast(castShadow);
                    }

                    // Receive Shadows checkbox
                    DrawPropertyLabel("Receive Shadows", ImGui::GetFrameHeight());

                    bool receiveShadow = meshRenderer->GetReceiveShadow();
                    if (ImGui::Checkbox("##ReceiveShadow", &receiveShadow))
                    {
                        meshRenderer->SetReceiveShadow(receiveShadow);
                    }

                    ImGui::Spacing();
                }
            });
    }
    inline void DrawMaterialOverrideUI(entt::entity e, Pitaya::Editor::InspectorPanel::AssetLabels& labels)
    {
        DrawComponentUI<Pitaya::Runtime::MaterialOverride>(e, ICON_FA_PAINT_ROLLER " Material Override",
            [&labels](Pitaya::Runtime::GameScene*, Pitaya::Runtime::MaterialOverride* materialOverride)
            {
                auto& materials = materialOverride->GetOverrideMaterials();
                labels.Materials.resize(materials.size());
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
                            size_t sourceIdx = 0;
                            if (payload->DataSize == sizeof(sourceIdx))
                            {
                                std::memcpy(&sourceIdx, payload->Data, sizeof(sourceIdx));
                                if (sourceIdx != i && sourceIdx < materials.size()) { std::swap(materials[sourceIdx], materials[i]); }
                            }
                        }
                        ImGui::EndDragDropTarget();
                    }

                    ImGui::Text("Element %zu", i);
                    const auto& style = ImGui::GetStyle();
                    const float deleteBtnWidth = ImGui::CalcTextSize(ICON_FA_TRASH_CAN).x + style.FramePadding.x * 2.0f;
                    const float reserve = deleteBtnWidth + style.ItemSpacing.x + 2.0f;
                    ImGui::SameLine();
                    if (ImGui::GetContentRegionAvail().x < reserve + ImGui::GetFontSize() * 8.0f)
                        ImGui::NewLine();
                    const float slotWidth = std::max(1.0f, ImGui::GetContentRegionAvail().x - reserve);
                    DrawAssetField(materials[i], labels.Materials[i], ICON_FA_FILE " None (Material)", slotWidth,
                        [&](const Pitaya::Core::GUID& id)
                        {
                            materials[i] = Pitaya::Asset::LoadAsset<Pitaya::Asset::Material>(id);
                        });

                    ImGui::SameLine();
                    if (ImGui::Button(ICON_FA_TRASH_CAN, ImVec2(deleteBtnWidth, 0))) { indexToRemove = (int)i; }

                    ImGui::EndGroup();
                    ImGui::PopID();
                }

                if (indexToRemove != -1) { materials.erase(materials.begin() + indexToRemove); }

                if (ImGui::Button(ICON_FA_PLUS " Add Slot", ImVec2(-2.0f, 0))) { materials.emplace_back(); }
                if (const auto id = Pitaya::Editor::AssetDragDrop::Accept<Pitaya::Asset::Material>())
                    materials.push_back(Pitaya::Asset::LoadAsset<Pitaya::Asset::Material>(id));
            });
    }
    inline bool DrawPhysicsAxisLocks(const char* label, glm::bvec3& locks)
    {
        const auto& style = ImGui::GetStyle();
        const float axisWidth = ImGui::GetFrameHeight() + style.ItemInnerSpacing.x + ImGui::CalcTextSize("X").x;
        DrawPropertyLabel(label, 3.0f * axisWidth + 2.0f * style.ItemSpacing.x);
        ImGui::PushID(label);
        constexpr const char* axes[] = { "X", "Y", "Z" };
        bool changed = false;
        for (int i = 0; i < 3; ++i)
        {
            if (i > 0)
            {
                ImGui::SameLine();
                if (ImGui::GetContentRegionAvail().x < axisWidth)
                    ImGui::NewLine();
            }
            changed |= ImGui::Checkbox(axes[i], &locks[i]);
        }
        ImGui::PopID();
        return changed;
    }
    inline void DrawBoxColliderUI(entt::entity e, Pitaya::Editor::InspectorPanel::AssetLabels&)
    {
        DrawComponentUI<Pitaya::Runtime::BoxCollider>(e, ICON_FA_BOX " Box Collider",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::BoxCollider* collider)
            {
                glm::vec3 center = collider->GetCenter();
                if (DrawVectorField("Center", center, 0.1f)) { collider->SetCenter(center); }

                glm::vec3 size = collider->GetHalfExtents() * 2.0f;
                if (DrawVectorField("Size", size, 0.1f))
                {
                    const glm::vec3 halfExtents = size * 0.5f;
                    if (halfExtents.x > 0.0f && halfExtents.y > 0.0f && halfExtents.z > 0.0f)
                        collider->SetHalfExtents(halfExtents);
                }
            });
    }
    inline void DrawRigidbodyUI(entt::entity e, Pitaya::Editor::InspectorPanel::AssetLabels&)
    {
        DrawComponentUI<Pitaya::Runtime::RigidBody>(e, ICON_FA_WEIGHT_HANGING " RigidBody",
            [](Pitaya::Runtime::GameScene*, Pitaya::Runtime::RigidBody* rigidBody)
            {
                constexpr std::array bodyTypes{
                    Pitaya::Physics::RigidBodyType::Static,
                    Pitaya::Physics::RigidBodyType::Kinematic,
                    Pitaya::Physics::RigidBodyType::Dynamic
                };
                DrawPropertyLabel("Body Type");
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
                    if (DrawFloatField("Mass", mass, 0.05f, std::numeric_limits<float>::min(), std::numeric_limits<float>::max(), ImGuiSliderFlags_AlwaysClamp))
                        rigidBody->SetMass(mass);

                    bool useGravity = rigidBody->GetUseGravity();
                    DrawPropertyLabel("Use Gravity", ImGui::GetFrameHeight());
                    if (ImGui::Checkbox("##UseGravity", &useGravity)) { rigidBody->SetUseGravity(useGravity); }

                    float linearDamping = rigidBody->GetLinearDamping();
                    if (DrawFloatField("Linear Damping", linearDamping, 0.01f, 0.0f, 1.0f, ImGuiSliderFlags_AlwaysClamp))
                        rigidBody->SetLinearDamping(linearDamping);

                    float angularDamping = rigidBody->GetAngularDamping();
                    if (DrawFloatField("Angular Damping", angularDamping, 0.01f, 0.0f, 1.0f, ImGuiSliderFlags_AlwaysClamp))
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
                        if (DrawVectorField("Linear", linearVelocity, 0.1f)) { rigidBody->SetInitialLinearVelocity(linearVelocity); }

                        glm::vec3 angularVelocity = glm::degrees(rigidBody->GetInitialAngularVelocity());
                        if (DrawVectorField("Angular (deg/s)", angularVelocity, 1.0f))
                            rigidBody->SetInitialAngularVelocity(glm::radians(angularVelocity));
                        ImGui::TreePop();
                    }
                }

                ImGui::SeparatorText("Collision Response");
                float friction = rigidBody->GetFriction();
                if (DrawFloatField("Friction", friction, 0.01f, 0.0f, std::numeric_limits<float>::max(), ImGuiSliderFlags_AlwaysClamp))
                    rigidBody->SetFriction(friction);

                float restitution = rigidBody->GetRestitution();
                if (DrawFloatField("Restitution", restitution, 0.01f, 0.0f, 1.0f, ImGuiSliderFlags_AlwaysClamp))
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
        if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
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
                Pitaya::Editor::ShowItemTooltip(script.FullName.c_str());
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

                // Attachments of the same script share a label but have independent widget state.
                const auto id = attached->GetScriptId(index).GetWords();
                ImGui::PushID(static_cast<int>(ImHashData(&id, sizeof(id))));
                header.resize(0);
                header.appendf(ICON_FA_FILE_CODE "  %s (Script)###Script", preview);

                const bool remove = DrawComponentSection(header.c_str(), true, [&]
                    {
                        DrawPropertyLabel("Script");
                        ImGui::SetNextItemWidth(-1.0f);
                        if (ImGui::BeginCombo("##Script", preview))
                        {
                            if (scripts.empty()) { ImGui::TextDisabled("No compiled scripts found"); }
                            for (size_t i = 0; i < scripts.size(); ++i)
                            {
                                if (ImGui::Selectable(GetScriptLabel(scripts, i), i == selected))
                                    attached->SetScriptTypeName(scripts[i].FullName, index);
                                Pitaya::Editor::ShowItemTooltip(scripts[i].FullName.c_str());
                                if (i == selected) { ImGui::SetItemDefaultFocus(); }
                            }
                            ImGui::EndCombo();
                        }
                        if (missing)
                        {
                            ImGui::PushTextWrapPos();
                            ImGui::TextDisabled("Missing script. Check the last build.");
                            ImGui::PopTextWrapPos();
                        }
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
        case Pitaya::Editor::GUI::Context::Selection::Type::Entity:
            if (materialEditor.Source && !materialEditor.Dirty)
                materialEditor = {};
            DrawEntity();
            break;
        case Pitaya::Editor::GUI::Context::Selection::Type::File:    DrawFile();   break;
    }
}
void Pitaya::Editor::InspectorPanel::DrawEntity()
{
    entt::entity entity = Pitaya::Editor::Editor::Instance().GetGUI().GetContext().Selection.SelectedEntity;
    const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion();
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
        item.DrawFunc(entity, assetLabels);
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
    auto& selection = Editor::Instance().GetGUI().GetContext().Selection;
    auto& edit = materialEditor;
    if (edit.Source.GetGUID() != selection.SelectedMaterial)
    {
        if (edit.Dirty)
        {
            ImGui::TextWrapped("There are unsaved changes to %s.", edit.Name.c_str());
            if (ImGui::Button("Continue Editing"))
                selection.SelectedMaterial = edit.Source.GetGUID();
            if (!ImGui::Button("Discard Changes"))
                return;
        }
        edit = {};
        edit.Source = Pitaya::Asset::LoadAsset<Pitaya::Asset::Material>(selection.SelectedMaterial);
    }

    if (!edit.Source.IsReady())
    {
        ImGui::TextDisabled("%s", edit.Source.GetState() == Pitaya::Asset::AssetStatus::Loading ?
            "Loading material..." : "Material unavailable. Reimport it from Project.");
        return;
    }

    if (!edit.Dirty && edit.SortId != edit.Source->SortId)
    {
        std::filesystem::path path;
        if (!Pitaya::Asset::GetAssetPathByGUID(selection.SelectedMaterial, path) ||
            Pitaya::IO::GetLastWriteTime(path, edit.Modified) != Pitaya::IO::FileResult::Success)
        {
            ImGui::TextDisabled("Material file unavailable.");
            return;
        }
        edit.Name = Pitaya::Core::ToUTF8(path.filename());
        edit.Data = edit.Source->ToData();
        edit.Shader = edit.Source->Shader;
        edit.LayoutHandle = {};
        edit.SortId = edit.Source->SortId;
    }

    ImGui::TextWrapped(ICON_FA_PAINT_ROLLER "  %s%s", edit.Name.c_str(), edit.Dirty ? " *" : "");
    ImGui::Separator();
    const auto selectShader = [&](const Pitaya::Core::GUID& selectionId)
    {
        const auto& id = selectionId ? selectionId : Pitaya::Asset::Shader::PBRStatic;
        if (edit.Shader.GetGUID() == id)
            return;

        edit.Shader = Pitaya::Asset::LoadAsset<Pitaya::Asset::Shader>(id);
        edit.Data.Shader = id;
        edit.Dirty = true;
    };
    DrawPropertyLabel("Shader");
    DrawAssetField(edit.Shader, edit.ShaderLabel, "Drop a shader", ImGui::GetContentRegionAvail().x, selectShader);
    if (ImGui::SmallButton("PBR Static"))
        selectShader(Pitaya::Asset::Shader::PBRStatic);
    ImGui::SameLine();
    if (ImGui::SmallButton("PBR Skinned"))
        selectShader(Pitaya::Asset::Shader::PBRSkinned);

    if (edit.Shader.IsReady())
        DrawMaterialProperties();
    else
        ImGui::TextDisabled("%s", edit.Shader.GetState() == Pitaya::Asset::AssetStatus::Loading ?
            "Loading shader..." : "Shader unavailable. Drop a different shader.");

    ImGui::Separator();
    const bool current = edit.SortId == edit.Source->SortId && edit.Source.GetState() == Pitaya::Asset::AssetStatus::Loaded;
    if (!current && edit.Dirty)
        ImGui::TextWrapped("The material changed on disk or is reloading. Revert to read the latest version.");

    ImGui::BeginDisabled(!edit.Dirty || !current || !edit.Shader.IsReady() || edit.Shader.GetState() != Pitaya::Asset::AssetStatus::Loaded);
    if (ImGui::Button(ICON_FA_FLOPPY_DISK " Save"))
        SaveMaterial();
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Revert"))
    {
        edit.Dirty = false;
        edit.SortId = 0;
        Pitaya::Asset::ReloadAsset(selection.SelectedMaterial);
    }
}
void Pitaya::Editor::InspectorPanel::DrawMaterialProperties()
{
    auto& edit = materialEditor;
    const auto& layout = edit.Shader->ParamLayout;
    // A published shader can change its layout without changing its GUID.
    if (edit.LayoutHandle != edit.Shader->ShaderHandle)
    {
        edit.Data.SetLayout(layout);
        edit.TextureLabels.resize(layout.TextureCount);
        edit.Textures.resize(layout.TextureCount);
        for (size_t i = 0; i < layout.Slots.size(); ++i)
        {
            const auto& slot = layout.Slots[i];
            if (slot.Type == Pitaya::Asset::ParamType::Texture)
                edit.Textures[slot.Index] = Pitaya::Asset::LoadAsset<Pitaya::Asset::Texture>(edit.Data.Properties[i].Texture);
        }
        edit.LayoutHandle = edit.Shader->ShaderHandle;
    }

    ImGui::Spacing();
    ImGui::SeparatorText(layout.Name.empty() ? "Properties" : layout.Name.c_str());
    for (size_t i = 0; i < layout.Slots.size(); ++i)
    {
        const auto& slot = layout.Slots[i];
        auto& property = edit.Data.Properties[i];
        ImGui::PushID(slot.Name.c_str());
        DrawPropertyLabel(slot.Name.c_str(), ImGui::GetFontSize() * 11.0f);
        const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x - ImGui::GetFrameHeight() - ImGui::GetStyle().ItemInnerSpacing.x);
        if (slot.Type == Pitaya::Asset::ParamType::Texture)
        {
            DrawAssetField(edit.Textures[slot.Index], edit.TextureLabels[slot.Index], "Drop a 2D texture", width,
                [&](const Pitaya::Core::GUID& id)
                {
                    if (id)
                    {
                        std::filesystem::path path;
                        if (!Pitaya::Asset::GetAssetPathByGUID(id, path) ||
                            Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(path.extension())) == ".cubemap")
                        {
                            Pitaya::Log::Warning("Drop a 2D texture onto {}.", slot.Name);
                            return;
                        }
                    }
                    property.Overridden = static_cast<bool>(id);
                    property.Texture = id ? id : slot.DefaultTexture;
                    edit.Textures[slot.Index] = Pitaya::Asset::LoadAsset<Pitaya::Asset::Texture>(property.Texture);
                    edit.Dirty = true;
                });
        }
        else
        {
            ImGui::SetNextItemWidth(width);
            auto value = property.Value;

            bool changed;
            if (slot.Type == Pitaya::Asset::ParamType::Float && slot.HasRange)
                changed = ImGui::SliderFloat("##Value", &value.x, slot.Min, slot.Max, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            else if (slot.Type == Pitaya::Asset::ParamType::Float)
                changed = ImGui::DragFloat("##Value", &value.x, 0.01f);
            else if (slot.IsColor)
                changed = ImGui::ColorEdit4("##Value", glm::value_ptr(value));
            else
                changed = ImGui::DragFloat4("##Value", glm::value_ptr(value), 0.01f);

            if (changed && std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z) && std::isfinite(value.w))
            {
                property.Overridden = true;
                property.Value = value;
                edit.Dirty = true;
            }
        }
        ImGui::SameLine(0, ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::BeginDisabled(!property.Overridden);
        if (ImGui::Button(ICON_FA_ROTATE_LEFT, ImVec2(ImGui::GetFrameHeight(), 0)))
        {
            property.Overridden = false;
            property.Value = slot.DefaultValue;
            property.Texture = slot.DefaultTexture;
            if (slot.Type == Pitaya::Asset::ParamType::Texture)
                edit.Textures[slot.Index] = Pitaya::Asset::LoadAsset<Pitaya::Asset::Texture>(property.Texture);
            edit.Dirty = true;
        }
        ImGui::EndDisabled();
        ShowItemTooltip("Reset to shader default");
        ImGui::PopID();
    }
}
void Pitaya::Editor::InspectorPanel::SaveMaterial()
{
    auto& edit = materialEditor;
    const auto id = edit.Source.GetGUID();
    std::filesystem::path path;
    std::filesystem::file_time_type modified;
    if (!Pitaya::Asset::GetAssetPathByGUID(id, path) || !path.generic_u8string().starts_with(u8"project:/") ||
        Pitaya::IO::GetLastWriteTime(path, modified) != Pitaya::IO::FileResult::Success || modified != edit.Modified)
    {
        Pitaya::Log::Error("Material {} changed on disk. Revert before saving.", edit.Name);
        return;
    }

    std::string text;
    if (!edit.Data.SerializeToString(text) || Pitaya::IO::WriteText(path, text) != Pitaya::IO::FileResult::Success)
    {
        Pitaya::Log::Error("Could not save material {}.", edit.Name);
        return;
    }
    edit.Dirty = false;
    if (!Pitaya::Asset::ReloadAsset(id))
        Pitaya::Log::Warning("Saved {}. Reimport it from Project to refresh.", edit.Name);
}
