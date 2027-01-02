#pragma once

#include<Asset/Common/FuncTable.h>
#include<Editor/GUI/ImGui/imgui.h>
#include<Editor/GUI/IconFontCppHeaders/IconsFontAwesome6.h>

#include<array>
#include<cstring>
#include<filesystem>
#include<string_view>

namespace Pitaya::Editor
{
    struct AssetDragDrop
    {
        enum class Kind : uint8_t
        {
            None, Metadata, Mesh, Material, RenderTarget, HDR, Texture, Shader, Dependency
        };

        static inline Kind Classify(std::string_view filename)
        {
            const auto dot = filename.rfind('.');
            if (dot == std::string_view::npos)
                return Kind::None;
            const auto ext = Pitaya::Core::ToLower(filename.substr(dot));
            if (ext == ".meta") { return Kind::Metadata; }
            if (ext == ".obj" || ext == ".fbx" || ext == ".gltf" || ext == ".glb" || ext == ".dae")
                return Kind::Mesh;
            if (ext == ".mat") { return Kind::Material; }
            if (ext == ".rt") { return Kind::RenderTarget; }
            if (ext == ".hdr") { return Kind::HDR; }
            if (ext == ".shader" || ext == ".vert" || ext == ".frag" || ext == ".geom")
                return Kind::Shader;
            if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" ||
                ext == ".tga" || ext == ".gif" || ext == ".cubemap")
                return Kind::Texture;
            if (ext == ".mtl" || ext == ".bin") { return Kind::Dependency; }
            return Kind::None;
        }

        static inline void Source(Kind kind, const std::filesystem::path& path, const char* label)
        {
            const char* type = PayloadType(kind);
            if (!type || !ImGui::BeginDragDropSource(ImGuiDragDropFlags_PayloadAutoExpire))
                return;

            // Registration can touch the filesystem. ImGui owns the ID for the rest of this drag.
            Pitaya::Core::GUID id;
            if (const auto* payload = ImGui::GetDragDropPayload())
            {
                id = Read(payload, type);
            }
            else
            {
                std::filesystem::path virtualPath;
                Pitaya::Asset::RegisterAssetFile(path, {}, virtualPath, id);
            }
            if (id)
            {
                ImGui::SetDragDropPayload(type, id.GetWords().data(), sizeof(id.GetWords()), ImGuiCond_Once);
                ImGui::Text(ICON_FA_FILE "  %s", label);
            }
            else
            {
                ImGui::SetDragDropPayload("PITAYA_UNRESOLVED_ASSET", nullptr, 0, ImGuiCond_Once);
                ImGui::TextDisabled("Cannot register %s. Check its path and metadata.", label);
            }
            ImGui::EndDragDropSource();
        }
        template<AssetType T>
        static inline Pitaya::Core::GUID Accept()
        {
            constexpr auto kind = KindFor<T>();
            static_assert(kind != Kind::None);
            if (!ImGui::BeginDragDropTarget())
                return {};

            const char* type = PayloadType(kind);
            ImGui::PushStyleColor(ImGuiCol_DragDropTarget, ImGui::GetStyleColorVec4(ImGuiCol_SliderGrab));
            const auto id = Read(ImGui::AcceptDragDropPayload(type), type);
            ImGui::PopStyleColor();
            ImGui::EndDragDropTarget();
            return id;
        }

    private:
        template<AssetType T>
        static constexpr Kind KindFor() noexcept
        {
            if constexpr (std::is_same_v<T, Pitaya::Asset::Mesh>) { return Kind::Mesh; }
            if constexpr (std::is_same_v<T, Pitaya::Asset::Material>) { return Kind::Material; }
            if constexpr (std::is_same_v<T, Pitaya::Asset::Shader>) { return Kind::Shader; }
            if constexpr (std::is_same_v<T, Pitaya::Asset::Texture>) { return Kind::Texture; }
            if constexpr (std::is_same_v<T, Pitaya::Asset::RenderTarget>) { return Kind::RenderTarget; }
            if constexpr (std::is_same_v<T, Pitaya::Asset::SkyBox>) { return Kind::HDR; }
            return Kind::None;
        }
        static constexpr const char* PayloadType(Kind kind) noexcept
        {
            switch (kind)
            {
            case Kind::Mesh:         return "PITAYA_MESH";
            case Kind::Material:     return "PITAYA_MATERIAL";
            case Kind::Shader:       return "PITAYA_SHADER";
            case Kind::Texture:      return "PITAYA_TEXTURE";
            case Kind::RenderTarget: return "PITAYA_RENDER_TARGET";
            case Kind::HDR:          return "PITAYA_HDR";
            default:                 return nullptr;
            }
        }
        static inline Pitaya::Core::GUID Read(const ImGuiPayload* payload, const char* type) noexcept
        {
            std::array<uint64_t, 2> words = {};
            if (payload && payload->IsDataType(type) && payload->DataSize == sizeof(words))
                std::memcpy(words.data(), payload->Data, sizeof(words));
            return Pitaya::Core::GUID(words);
        }
    };
}
