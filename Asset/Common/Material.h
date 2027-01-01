#pragma once

#include<Asset/Common/AssetRef.h>
#include<Asset/Common/FuncTable.h>
#include<Asset/Common/MaterialData.h>
#include<eastl/string_view.h>
#include<eastl/vector.h>
#include<atomic>

namespace Pitaya::Asset
{
    struct Material : public Pitaya::Serialize::Serializable
    {
        Pitaya::Asset::AssetRef<Pitaya::Asset::Shader> Shader = nullptr;
        eastl::vector<float> FloatParams;
        eastl::vector<glm::vec4> VectorParams;
        eastl::vector<Pitaya::Asset::AssetRef<Pitaya::Asset::Texture>> Textures;

        Pitaya::Render::RenderQueue RenderQueue = Pitaya::Render::RenderQueue::Geometry;
        const uint32_t SortId = Next();
        uint8_t DrawOrder = 0;
        bool DepthTest = true;
        bool Blend = false;
        bool CullFace = true;

        // An optional texture can become resident independently of its material.
        std::array<Pitaya::Asset::AssetRef<Texture>, 6> FallbackTextures;

    public:
        inline static constexpr const Pitaya::Core::GUID PBR = Pitaya::Core::GUID("00000000-0000-0001-0000-000000000001");

    public:
        inline Texture* ResolveTexture(size_t slot) const noexcept
        {
            if (slot < Textures.size())
            {
                auto* texture = Textures[slot].Get();
                if (texture && texture->Type == Pitaya::Graphic::TextureType::Texture2D)
                    return texture;
            }
            return slot < FallbackTextures.size() ? FallbackTextures[slot].Get() : nullptr;
        }
        void Apply(const MaterialData& data)
        {
            VectorParams = { data.BaseColorFactor, data.EmissiveFactor };
            FloatParams = { data.MetallicFactor, data.RoughnessFactor, data.OcclusionStrength, data.AlphaCutoff };
            Textures.resize(data.Textures.size());
            RenderQueue = data.RenderQueue;
            DrawOrder = data.DrawOrder;
            DepthTest = data.DepthTest;
            Blend = data.Blend;
            CullFace = data.CullFace;
        }
        void SetFloat(eastl::string_view name, float value)
        {
            if (const auto* slot = FindSlot(name, ParamType::Float))
            {
                if (slot->Index >= FloatParams.size())
                    FloatParams.resize(slot->Index + 1);

                FloatParams[slot->Index] = value;
            }
        }
        void SetVec4(eastl::string_view name, glm::vec4 value)
        {
            if (const auto* slot = FindSlot(name, ParamType::Vector))
            {
                if (slot->Index >= VectorParams.size())
                    VectorParams.resize(slot->Index + 1, glm::vec4(0.0f));

                VectorParams[slot->Index] = value;
            }
        }
        void SetTexture(eastl::string_view name, Pitaya::Core::GUID guid)
        {
            if (const auto* slot = FindSlot(name, ParamType::Texture))
            {
                if (slot->Index >= Textures.size())
                    Textures.resize(slot->Index + 1);

                Textures[slot->Index] = Pitaya::Asset::LoadAsset<Pitaya::Asset::Texture>(guid);
            }
        }

    private:
        inline static uint32_t Next() noexcept
        {
            static std::atomic<uint32_t> sortId{ 1 };
            return sortId.fetch_add(1, std::memory_order_relaxed);
        }
        inline const ParamSlot* FindSlot(eastl::string_view name, ParamType type) const
        {
            if (const auto* shader = Shader.Get())
            {
                for (const auto& slot : shader->ParamLayout.Slots)
                {
                    if (slot.Type == type && slot.Name == name)
                        return &slot;
                }
            }
            return nullptr;
        }

    private:
        void Serialize(Pitaya::Serialize::SerializeContext& context) const override
        {
            MaterialData data;
            if (Shader)
                data.Shader = Shader.GetGUID();

            for (size_t i = 0; i < data.Textures.size() && i < Textures.size(); ++i)
            {
                if (Textures[i])
                    data.Textures[i] = Textures[i].GetGUID();
            }

            if (VectorParams.size() > 0) { data.BaseColorFactor = VectorParams[0]; }
            if (VectorParams.size() > 1) { data.EmissiveFactor = VectorParams[1]; }
            if (FloatParams.size() > 0) { data.MetallicFactor = FloatParams[0]; }
            if (FloatParams.size() > 1) { data.RoughnessFactor = FloatParams[1]; }
            if (FloatParams.size() > 2) { data.OcclusionStrength = FloatParams[2]; }
            if (FloatParams.size() > 3) { data.AlphaCutoff = FloatParams[3]; }
            data.RenderQueue = RenderQueue;
            data.DrawOrder = DrawOrder;
            data.DepthTest = DepthTest;
            data.Blend = Blend;
            data.CullFace = CullFace;
            data.Serialize(context);
        }
        void Deserialize(const Pitaya::Serialize::DeserializeContext& context) override
        {
            MaterialData data;
            data.Deserialize(context);
            Apply(data);
            Shader = Pitaya::Asset::LoadAsset<Pitaya::Asset::Shader>(data.Shader);
            for (size_t i = 0; i < data.Textures.size(); ++i)
                Textures[i] = Pitaya::Asset::LoadAsset<Pitaya::Asset::Texture>(data.Textures[i]);
        }
    };
}
