#pragma once

#include<Asset/Common/AssetRef.h>
#include<Asset/Common/FuncTable.h>
#include<Asset/Common/MaterialData.h>
#include<eastl/string_view.h>
#include<eastl/vector.h>
#include<eastl/fixed_vector.h>
#include<atomic>

namespace Pitaya::Asset
{
    struct Material : public Pitaya::Serialize::Serializable
    {
        Pitaya::Asset::AssetRef<Shader> Shader = nullptr;
        eastl::vector<float> FloatParams;
        eastl::vector<glm::vec4> VectorParams;
        eastl::vector<AssetRef<Texture>> Textures;

        Pitaya::Render::RenderQueue RenderQueue = Pitaya::Render::RenderQueue::Geometry;
        const uint32_t SortId = Next();
        uint8_t DrawOrder = 0;
        bool DepthTest = true;
        bool Blend = false;
        bool CullFace = true;

    private:
        eastl::fixed_vector<uint8_t, 12> overrides;
        eastl::vector<Pitaya::Core::GUID> missingTextures;

    public:
        inline static constexpr const Pitaya::Core::GUID PBR = Pitaya::Core::GUID("00000000-0000-0001-0000-000000000001");

    public:
        inline const Texture* ResolveTexture(const ParamSlot& slot) const
        {
            if (slot.Index < Textures.size())
            {
                const auto* texture = Textures[slot.Index].Get();
                if (texture && texture->Type == Pitaya::Graphic::TextureType::Texture2D)
                    return texture;
            }

            if (!Shader)
                return nullptr;

            const auto* texture = Pitaya::Asset::FindBuiltIn<Pitaya::Asset::Texture>(slot.DefaultTexture);
            return texture && texture->Type == Pitaya::Graphic::TextureType::Texture2D ? texture : nullptr;
        }
        // Resolve names only when a description or its shader changes. Drawing uses dense indices.
        void Apply(MaterialData& data, const MaterialParamLayout& layout)
        {
            data.SetLayout(layout);
            overrides.resize(layout.Slots.size());
            FloatParams.resize(layout.FloatCount);
            VectorParams.resize(layout.VectorCount);
            Textures.resize(layout.TextureCount);
            missingTextures.clear();
            for (size_t i = 0; i < layout.Slots.size(); ++i)
            {
                const auto& slot = layout.Slots[i];
                const auto& property = data.Properties[i];
                overrides[i] = property.Overridden;
                switch (slot.Type)
                {
                    case ParamType::Float:
                        FloatParams[slot.Index] = property.Value.x;
                        break;
                    case ParamType::Vector:
                        VectorParams[slot.Index] = property.Value;
                        break;
                    case ParamType::Texture:
                        BindTexture(slot, property.Texture);
                        break;
                    default:
                        break;
                }
            }
            RenderQueue = data.RenderQueue;
            DrawOrder = data.DrawOrder;
            DepthTest = data.DepthTest;
            Blend = data.Blend;
            CullFace = data.CullFace;
        }
        MaterialData ToData() const
        {
            MaterialData data;
            data.RenderQueue = RenderQueue;
            data.DrawOrder = DrawOrder;
            data.DepthTest = DepthTest;
            data.Blend = Blend;
            data.CullFace = CullFace;
            const auto* shader = Shader.Get();
            if (!shader)
                return data;

            data.Shader = Shader.GetGUID();
            const auto& layout = shader->ParamLayout;
            data.SetLayout(layout);
            for (size_t i = 0; i < layout.Slots.size(); ++i)
            {
                const auto& slot = layout.Slots[i];
                auto& property = data.Properties[i];
                property.Overridden = layout.IsStandard || (i < overrides.size() && overrides[i]);
                switch (slot.Type)
                {
                    case ParamType::Float:
                        if (slot.Index < FloatParams.size())
                            property.Value.x = FloatParams[slot.Index];
                        break;

                    case ParamType::Vector:
                        if (slot.Index < VectorParams.size())
                            property.Value = VectorParams[slot.Index];
                        break;

                    case ParamType::Texture:
                        if (slot.Index < Textures.size() && Textures[slot.Index])
                            property.Texture = Textures[slot.Index].GetGUID();
                        else if (slot.Index < missingTextures.size() && missingTextures[slot.Index])
                            property.Texture = missingTextures[slot.Index];
                        break;

                    default:
                        break;
                }
                // Direct changes to public parameter arrays are overrides too.
                if (!property.Overridden)
                {
                    if (slot.Type == ParamType::Texture)
                    {
                        property.Overridden = property.Texture != slot.DefaultTexture;
                    }
                    else
                    {
                        property.Overridden = property.Value != slot.DefaultValue;
                    }
                }
            }
            return data;
        }
        void SetFloat(eastl::string_view name, float value)
        {
            if (const auto* slot = FindSlot(name, ParamType::Float))
            {
                if (slot->Index >= FloatParams.size())
                    FloatParams.resize(slot->Index + 1);

                FloatParams[slot->Index] = value;
                MarkOverride(slot);
            }
        }
        void SetVec4(eastl::string_view name, glm::vec4 value)
        {
            if (const auto* slot = FindSlot(name, ParamType::Vector))
            {
                if (slot->Index >= VectorParams.size())
                    VectorParams.resize(slot->Index + 1, glm::vec4(0.0f));

                VectorParams[slot->Index] = value;
                MarkOverride(slot);
            }
        }
        void SetTexture(eastl::string_view name, const Pitaya::Core::GUID& guid)
        {
            if (const auto* slot = FindSlot(name, ParamType::Texture))
            {
                if (slot->Index >= Textures.size())
                    Textures.resize(slot->Index + 1);

                BindTexture(*slot, guid);
                MarkOverride(slot);
            }
        }

    private:
        inline void MarkOverride(const ParamSlot* slot)
        {
            const size_t index = slot - Shader->ParamLayout.Slots.data();
            if (index < overrides.size())
                overrides[index] = true;
        }
        inline void BindTexture(const ParamSlot& slot, const Pitaya::Core::GUID& guid)
        {
            const auto& textureId = guid ? guid : slot.DefaultTexture;

            Textures[slot.Index] = Pitaya::Asset::LoadAsset<Texture>(textureId);
            // Keep an unresolved reference through saves and shader reloads without copying every live GUID.
            if (!Textures[slot.Index])
            {
                if (missingTextures.size() <= slot.Index)
                    missingTextures.resize(slot.Index + 1);
                missingTextures[slot.Index] = textureId;
            }
            else if (slot.Index < missingTextures.size())
            {
                missingTextures[slot.Index] = {};
            }
        }
        inline const ParamSlot* FindSlot(eastl::string_view name, ParamType type) const
        {
            const auto* shader = Shader.Get();
            return shader ? shader->ParamLayout.FindSlot(name, type) : nullptr;
        }

    private:
        inline static uint32_t Next() noexcept
        {
            static std::atomic<uint32_t> sortId{ 1 };
            return sortId.fetch_add(1, std::memory_order_relaxed);
        }

    private:
        void Serialize(Pitaya::Serialize::SerializeContext& context) const override
        {
            ToData().Serialize(context);
        }
        void Deserialize(const Pitaya::Serialize::DeserializeContext& context) override
        {
            MaterialData data;
            data.Deserialize(context);
            auto shader = Pitaya::Asset::LoadAsset<Pitaya::Asset::Shader>(data.Shader);
            if (!shader.IsReady())
                throw std::runtime_error("Load the material through AssetHub while its shader is pending.");

            Shader = std::move(shader);
            Apply(data, Shader->ParamLayout);
        }
    };
}
