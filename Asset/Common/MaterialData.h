#pragma once

#include<Asset/Common/Shader.h>
#include<Asset/Common/Texture.h>
#include<Render/Common/RenderQueue.h>
#include<Serialize/Serializable.h>
#include<array>
#include<cctype>
#include<stdexcept>
#include<string>

namespace Pitaya::Asset
{
    // A CPU description. Loading this data never resolves its references.
    struct MaterialData final : public Pitaya::Serialize::Serializable
    {
        Pitaya::Core::GUID Shader = Pitaya::Asset::Shader::PBRStatic;
        std::array<Pitaya::Core::GUID, 6> Textures =
        {
            Texture::White, Texture::FlatNormal, Texture::White, Texture::White, Texture::White, Texture::Black
        };

        glm::vec4 BaseColorFactor{ 1.0f };
        glm::vec4 EmissiveFactor{ 0.0f, 0.0f, 0.0f, 1.0f };
        float MetallicFactor = 0.0f;
        float RoughnessFactor = 0.5f;
        float OcclusionStrength = 1.0f;
        float AlphaCutoff = 0.5f;

        Pitaya::Render::RenderQueue RenderQueue = Pitaya::Render::RenderQueue::Geometry;
        uint8_t DrawOrder = 0;
        bool DepthTest = true;
        bool Blend = false;
        bool CullFace = true;

    private:
        inline static constexpr std::array<const char*, 6> TextureNames =
        {
            "uAlbedoMap", "uNormalMap", "uMetallicMap", "uRoughnessMap", "uAOMap", "uEmissiveMap"
        };

    public:
        static MaterialParamLayout CreateLayout()
        {
            MaterialParamLayout layout
            {
                {
                    { "BaseColorFactor", ParamType::Vector, 0, 0, 16 },
                    { "EmissiveFactor", ParamType::Vector, 1, 16, 16 },
                    { "MetallicFactor", ParamType::Float, 0, 32, 4 },
                    { "RoughnessFactor", ParamType::Float, 1, 36, 4 },
                    { "OcclusionStrength", ParamType::Float, 2, 40, 4 },
                    { "AlphaCutoff", ParamType::Float, 3, 44, 4 }
                }, 2, 4, 6, 96
            };
            for (uint32_t i = 0; i < layout.TextureCount; ++i)
                layout.Slots.push_back({ TextureNames[i], ParamType::Texture, i, 48 + i * 8, 8 });

            return layout;
        }
        void Serialize(Pitaya::Serialize::SerializeContext& context) const override
        {
            context.GetSubContext("Shader").Write("GUID", Shader.ToString());
            auto& textures = context.GetSubContext("Textures");
            for (size_t i = 0; i < Textures.size(); ++i)
                textures.GetSubContext(TextureNames[i]).Write("GUID", Textures[i].ToString());

            auto& params = context.GetSubContext("Parameters");
            params.Write("BaseColorFactor", BaseColorFactor);
            params.Write("EmissiveFactor", EmissiveFactor);
            params.Write("MetallicFactor", MetallicFactor);
            params.Write("RoughnessFactor", RoughnessFactor);
            params.Write("OcclusionStrength", OcclusionStrength);
            params.Write("AlphaCutoff", AlphaCutoff);

            context.Write("RenderQueue", Pitaya::Render::GetRenderQueueName(RenderQueue));
            context.Write("DrawOrder", static_cast<uint32_t>(DrawOrder));
            context.Write("DepthTest", DepthTest);
            context.Write("Blend", Blend);
            context.Write("CullFace", CullFace);
        }
        void Deserialize(const Pitaya::Serialize::DeserializeContext& context) override
        {
            MaterialData data;
            if (!context.HasSubContext("Shader"))
                throw std::runtime_error("Material has no Shader.");

            data.Shader = ReadGUID(context.GetSubContext("Shader"));
            if (!data.Shader)
                throw std::runtime_error("Material has an empty Shader GUID.");

            // The old Static shader predates separate PBR static and skinned shaders.
            if (data.Shader == Pitaya::Core::GUID("00000000-0000-0000-0001-000000000000"))
                data.Shader = Pitaya::Asset::Shader::PBRStatic;

            if (context.HasSubContext("Textures"))
            {
                const auto& textures = context.GetSubContext("Textures");
                constexpr const char* legacyNames[] = { "Type_0", "Type_2", "Type_3", "Type_4", "Type_5", "Type_6" };
                for (size_t i = 0; i < data.Textures.size(); ++i)
                {
                    const char* key = textures.HasSubContext(TextureNames[i]) ? TextureNames[i] : legacyNames[i];
                    if (textures.HasSubContext(key))
                    {
                        if (const auto guid = ReadGUID(textures.GetSubContext(key)))
                            data.Textures[i] = guid;
                    }
                }
            }

            if (context.HasSubContext("Parameters"))
            {
                const auto& params = context.GetSubContext("Parameters");
                params.Read("BaseColorFactor", data.BaseColorFactor);
                params.Read("EmissiveFactor", data.EmissiveFactor);
                params.Read("MetallicFactor", data.MetallicFactor);
                params.Read("RoughnessFactor", data.RoughnessFactor);
                params.Read("OcclusionStrength", data.OcclusionStrength);
                params.Read("AlphaCutoff", data.AlphaCutoff);
            }

            std::string queue;
            if (context.HasSubContext("RendererQueue"))
                context.GetSubContext("RendererQueue").Read("Type", queue);
            if (context.Read("RenderQueue", queue) || !queue.empty())
            {
                for (const auto value : { Render::RenderQueue::Background, Render::RenderQueue::Geometry,
                    Render::RenderQueue::AlphaTest, Render::RenderQueue::Transparent, Render::RenderQueue::Overlay })
                {
                    if (queue == Render::GetRenderQueueName(value))
                        data.RenderQueue = value;
                }
            }

            uint32_t order = 0;
            if (!context.Read("DrawOrder", order) && context.HasSubContext("Draworder"))
                context.GetSubContext("Draworder").Read("Value", order);
            if (order > UINT8_MAX)
                throw std::runtime_error("Invalid material draw order.");

            data.DrawOrder = static_cast<uint8_t>(order);
            context.Read("DepthTest", data.DepthTest);
            context.Read("Blend", data.Blend);
            context.Read("CullFace", data.CullFace);
            *this = data;
        }

    private:
        static Pitaya::Core::GUID ReadGUID(const Pitaya::Serialize::DeserializeContext& context)
        {
            std::string text;
            if (!context.Read("GUID", text) || text.size() != 36)
                throw std::runtime_error("Invalid material GUID.");

            for (size_t i = 0; i < text.size(); ++i)
            {
                const bool separator = i == 8 || i == 13 || i == 18 || i == 23;
                if (separator ? text[i] != '-' : !std::isxdigit(static_cast<unsigned char>(text[i])))
                    throw std::runtime_error("Invalid material GUID.");
            }
            return Pitaya::Core::GUID(text);
        }
    };
}
