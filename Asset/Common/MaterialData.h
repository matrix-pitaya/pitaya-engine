#pragma once

#include<Asset/Common/Shader.h>
#include<Asset/Common/Texture.h>
#include<Render/Common/RenderQueue.h>
#include<Serialize/Serializable.h>
#include<array>
#include<cctype>
#include<cmath>
#include<eastl/unordered_map.h>
#include<eastl/unordered_set.h>
#include<stdexcept>
#include<string>
#include<utility>

namespace Pitaya::Asset
{
    struct MaterialProperty
    {
        eastl::string Name;
        ParamType Type = ParamType::Invalid;
        glm::vec4 Value{ 0.0f };
        Pitaya::Core::GUID Texture;
        bool Overridden = true;
    };

    // A CPU description. Loading this data never resolves its references.
    struct MaterialData final : public Pitaya::Serialize::Serializable
    {
        Pitaya::Core::GUID Shader = Pitaya::Asset::Shader::PBRStatic;
        eastl::vector<MaterialProperty> Properties;

        // Legacy PBR files and imported meshes use named fields until a shader is resolved.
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
                    { "BaseColorFactor", ParamType::Vector, 0, 0, 16, glm::vec4(1.0f), {}, true },
                    { "EmissiveFactor", ParamType::Vector, 1, 16, 16, glm::vec4(0, 0, 0, 1), {}, true },
                    { "MetallicFactor", ParamType::Float, 0, 32, 4, glm::vec4(0.0f), {}, false, true },
                    { "RoughnessFactor", ParamType::Float, 1, 36, 4, glm::vec4(0.5f), {}, false, true },
                    { "OcclusionStrength", ParamType::Float, 2, 40, 4, glm::vec4(1.0f), {}, false, true },
                    { "AlphaCutoff", ParamType::Float, 3, 44, 4, glm::vec4(0.5f), {}, false, true }
                }, 2, 4, 6, 96, "Standard PBR", true
            };
            const MaterialData defaults;
            for (uint32_t i = 0; i < layout.TextureCount; ++i)
                layout.Slots.push_back({ TextureNames[i], ParamType::Texture, i, 48 + i * 8, 8, {}, defaults.Textures[i] });

            return layout;
        }
        void SetLayout(const MaterialParamLayout& layout)
        {
            // Match overrides by name and type, never by the order of the old shader's slots.
            eastl::unordered_map<eastl::string_view, const MaterialProperty*> overrides;
            if (!Properties.empty())
            {
                overrides.reserve(Properties.size());
                for (const auto& property : Properties)
                    overrides.emplace(property.Name, &property);
            }

            eastl::vector<MaterialProperty> ordered;
            ordered.reserve(layout.Slots.size());
            for (const auto& slot : layout.Slots)
            {
                auto& property = ordered.emplace_back(MaterialProperty{ slot.Name, slot.Type, slot.DefaultValue, slot.DefaultTexture, false });
                const auto it = overrides.find(slot.Name);
                if (it != overrides.end() && it->second->Type == slot.Type && it->second->Overridden)
                {
                    property.Overridden = true;
                    property.Value = it->second->Value;
                    if (it->second->Texture)
                        property.Texture = it->second->Texture;
                }
                if (layout.IsStandard)
                {
                    SynchronizeStandard(slot, property, Properties.empty());
                    if (Properties.empty())
                        property.Overridden = property.Value != slot.DefaultValue || property.Texture != slot.DefaultTexture;
                }
            }
            Properties.swap(ordered);
        }
        void Serialize(Pitaya::Serialize::SerializeContext& context) const override
        {
            context.GetSubContext("Shader").Write("GUID", Shader.ToString().data());
            if (Shader == Pitaya::Asset::Shader::PBRStatic || Shader == Pitaya::Asset::Shader::PBRSkinned)
                WriteStandard(context);
            else if (!Properties.empty())
                WriteProperties(context.GetSubContext("Properties"));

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

            if (context.HasSubContext("Properties"))
                data.ReadProperties(context.GetSubContext("Properties"));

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
            *this = std::move(data);
        }

    private:
        void SynchronizeStandard(const ParamSlot& slot, MaterialProperty& property, bool readLegacy)
        {
            glm::vec4* vectors[] = { &BaseColorFactor, &EmissiveFactor };
            float* floats[] = { &MetallicFactor, &RoughnessFactor, &OcclusionStrength, &AlphaCutoff };
            const auto synchronize = [readLegacy](auto& field, auto& value)
            {
                if (readLegacy)
                {
                    value = field;
                }
                else
                {
                    field = value;
                }
            };
            switch (slot.Type)
            {
                case ParamType::Float: synchronize(*floats[slot.Index], property.Value.x); break;
                case ParamType::Vector: synchronize(*vectors[slot.Index], property.Value); break;
                case ParamType::Texture: synchronize(Textures[slot.Index], property.Texture); break;
                default: break;
            }
        }
        void WriteStandard(Pitaya::Serialize::SerializeContext& context) const
        {
            auto& textures = context.GetSubContext("Textures");
            auto& params = context.GetSubContext("Parameters");
            if (!Properties.empty())
            {
                // Edits in the Inspector are authoritative until the next layout change.
                for (const auto& property : Properties)
                {
                    switch (property.Type)
                    {
                        case ParamType::Texture: textures.GetSubContext(property.Name).Write("GUID", property.Texture.ToString().data()); break;
                        case ParamType::Vector: params.Write(property.Name, property.Value); break;
                        case ParamType::Float: params.Write(property.Name, property.Value.x); break;
                        default: throw std::runtime_error("Invalid PBR material property.");
                    }
                }
                return;
            }

            for (size_t i = 0; i < Textures.size(); ++i)
                textures.GetSubContext(TextureNames[i]).Write("GUID", Textures[i].ToString().data());
            params.Write("BaseColorFactor", BaseColorFactor);
            params.Write("EmissiveFactor", EmissiveFactor);
            params.Write("MetallicFactor", MetallicFactor);
            params.Write("RoughnessFactor", RoughnessFactor);
            params.Write("OcclusionStrength", OcclusionStrength);
            params.Write("AlphaCutoff", AlphaCutoff);
        }
        void WriteProperties(Pitaya::Serialize::SerializeContext& context) const
        {
            for (const auto& property : Properties)
            {
                if (!property.Overridden)
                    continue;

                auto& entry = context.GetSubContext(property.Name);
                switch (property.Type)
                {
                    case ParamType::Float:
                        entry.Write("Type", "Float");
                        entry.Write("Value", property.Value.x);
                        break;
                    case ParamType::Vector:
                        entry.Write("Type", "Vector");
                        entry.Write("Value", property.Value);
                        break;
                    case ParamType::Texture:
                        entry.Write("Type", "Texture2D");
                        entry.Write("GUID", property.Texture.ToString().data());
                        break;
                    default:
                        throw std::runtime_error("Invalid material property.");
                }
            }
        }
        void ReadProperties(const Pitaya::Serialize::DeserializeContext& context)
        {
            auto names = context.GetAllSubKeys();
            Properties.reserve(names.size());
            eastl::unordered_set<eastl::string_view> seen;
            for (const auto& name : names)
            {
                if (name.empty() || !seen.emplace(name).second)
                    throw std::runtime_error("Empty or duplicate material property name.");

                const auto& entry = context.GetSubContext(name);
                auto& property = Properties.emplace_back();
                property.Name = name;
                eastl::string type;
                if (!entry.Read("Type", type))
                    throw std::runtime_error("Missing material property type.");

                if (type == "Float")
                {
                    property.Type = ParamType::Float;
                    if (!entry.Read("Value", property.Value.x) || !std::isfinite(property.Value.x))
                        throw std::runtime_error("Invalid material float.");
                }
                else if (type == "Vector" || type == "Vector4" || type == "Color")
                {
                    property.Type = ParamType::Vector;
                    if (!entry.Read("Value", property.Value) || !std::isfinite(property.Value.x) || !std::isfinite(property.Value.y) ||
                        !std::isfinite(property.Value.z) || !std::isfinite(property.Value.w))
                        throw std::runtime_error("Invalid material vector.");
                }
                else if (type == "Texture2D")
                {
                    property.Type = ParamType::Texture;
                    property.Texture = ReadGUID(entry);
                }
                else
                {
                    throw std::runtime_error("Unsupported material property type.");
                }
            }
        }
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
