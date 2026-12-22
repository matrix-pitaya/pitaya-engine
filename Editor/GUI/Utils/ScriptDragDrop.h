#pragma once

#include<Editor/GUI/ImGui/imgui.h>
#include<Editor/GUI/IconFontCppHeaders/IconsFontAwesome6.h>
#include<Editor/Script/ScriptRegistry.h>
#include<Runtime/Component/Script.h>
#include<Runtime/GameScene.h>

#include<utility>

namespace Pitaya::Editor
{
    inline bool AttachScript(Pitaya::Runtime::GameScene* scene, entt::entity entity, eastl::string_view name)
    {
        auto& ecs = scene->GetECS();
        if (!ecs.HasComponent<Pitaya::Runtime::Metadata>(entity))
            return false;

        if (auto* scripts = ecs.GetComponent<Pitaya::Runtime::Script>(entity))
            return scripts->AddScript(name);

        Pitaya::Runtime::Script scripts;
        if (!scripts.AddScript(name))
            return false;

        ecs.AddComponent<Pitaya::Runtime::Script>(entity, std::move(scripts));
        return true;
    }

    struct ScriptDragDrop
    {
        static inline void Source(const ScriptRegistry& registry, const std::filesystem::path& path)
        {
            if (!ImGui::BeginDragDropSource(ImGuiDragDropFlags_PayloadAutoExpire))
                return;

            if (const auto* script = registry.FindBySource(path))
            {
                // ImGui owns the name even if a compiler refresh swaps the registry mid-drag.
                ImGui::SetDragDropPayload(Payload, script->FullName.c_str(), script->FullName.size() + 1);
                ImGui::Text(ICON_FA_FILE_CODE "  %s", script->FullName.c_str());
            }
            else
            {
                ImGui::SetDragDropPayload("UNRESOLVED_SCRIPT", nullptr, 0);
                ImGui::TextUnformatted("No unique compiled Behaviour for this file.");
                ImGui::TextDisabled("Check the class and run Compile Scripts.");
            }
            ImGui::EndDragDropSource();
        }
        static inline bool Accept(const ScriptRegistry& registry, Pitaya::Runtime::GameScene* scene, entt::entity entity)
        {
            ImGui::PushStyleColor(ImGuiCol_DragDropTarget, ImGui::GetStyleColorVec4(ImGuiCol_SliderGrab));
            const auto* payload = ImGui::AcceptDragDropPayload(Payload);
            ImGui::PopStyleColor();
            if (!payload || payload->DataSize <= 1)
                return false;

            const eastl::string_view name(static_cast<const char*>(payload->Data), static_cast<std::size_t>(payload->DataSize - 1));
            for (const auto& script : registry.GetScripts())
            {
                if (script.FullName == name)
                    return AttachScript(scene, entity, name);
            }
            return false;
        }

    private:
        inline static constexpr const char* Payload = "PITAYA_SCRIPT";
    };
}
