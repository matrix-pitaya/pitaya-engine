#pragma once

#include<Asset/Common/MaterialParamLayout.h>
#include<Asset/Common/Texture.h>
#include<Core/Utils/Path.h>
#include<Serialize/Serializable.h>

#include<eastl/algorithm.h>
#include<cmath>
#include<filesystem>
#include<stdexcept>
#include<string>
#include<string_view>
#include<utility>

namespace Pitaya::Import
{
	struct ShaderDescriptor final : public Pitaya::Serialize::Serializable
	{
		eastl::string Name;
		std::filesystem::path Vertex;
		std::filesystem::path Fragment;
		std::filesystem::path Geometry;
		// Only the importer assigns indices, byte offsets and sizes.
		eastl::vector<Pitaya::Asset::ParamSlot> Properties;

	public:
		void Serialize(Pitaya::Serialize::SerializeContext& context) const override
		{
			if (!Name.empty() || !Vertex.empty() || !Fragment.empty() || !Geometry.empty())
			{
				auto& shader = context.GetSubContext("Shader");
				if (!Name.empty())
					shader.Write("Name", Name);
				if (!Vertex.empty())
					shader.Write("Vertex", Pitaya::Core::ToUTF8(Vertex));
				if (!Fragment.empty())
					shader.Write("Fragment", Pitaya::Core::ToUTF8(Fragment));
				if (!Geometry.empty())
					shader.Write("Geometry", Pitaya::Core::ToUTF8(Geometry));
			}

			if (Properties.empty())
				return;

			auto& properties = context.GetSubContext("Properties");
			for (const auto& slot : Properties)
			{
				auto& property = properties.GetSubContext(slot.Name);
				switch (slot.Type)
				{
					case Pitaya::Asset::ParamType::Float:
						property.Write("Type", "Float");
						property.Write("Default", slot.DefaultValue.x);
						if (slot.HasRange)
							property.Write("Range", glm::vec2(slot.Min, slot.Max));
						break;
					case Pitaya::Asset::ParamType::Vector:
						property.Write("Type", slot.IsColor ? "Color" : "Vector4");
						property.Write("Default", slot.DefaultValue);
						break;
					case Pitaya::Asset::ParamType::Texture:
						property.Write("Type", "Texture2D");
						property.Write("Default", GetTextureName(slot.DefaultTexture));
						break;
					default:
						throw std::runtime_error("Unsupported shader property type.");
				}
			}
		}
		void Deserialize(const Pitaya::Serialize::DeserializeContext& context) override
		{
			ShaderDescriptor descriptor;
			if (!context.IsNull())
			{
				auto keys = context.GetAllSubKeys(true);
				const bool rootProperties = Contains(keys, "Properties");
				const bool nested = Contains(keys, "Shader");
				const auto& shader = nested ? context.GetSubContext("Shader") : context;
				if (nested)
					keys = shader.GetAllSubKeys(true);

				if (Contains(keys, "Name") && (!shader.Read("Name", descriptor.Name) ||
					descriptor.Name.empty() || descriptor.Name.find('\0') != eastl::string::npos))
					throw std::runtime_error("Invalid shader name.");

				if (Contains(keys, "Vertex"))
					descriptor.Vertex = ReadStage(shader, "Vertex");
				if (Contains(keys, "Fragment"))
					descriptor.Fragment = ReadStage(shader, "Fragment");
				if (Contains(keys, "Geometry"))
					descriptor.Geometry = ReadStage(shader, "Geometry");

				const bool nestedProperties = nested && Contains(keys, "Properties");
				if (rootProperties && nestedProperties)
					throw std::runtime_error("Shader properties must be declared in one section.");

				if (rootProperties || nestedProperties)
					descriptor.ReadProperties((rootProperties ? context : shader).GetSubContext("Properties"));
			}
			*this = std::move(descriptor);
		}

	private:
		static bool Contains(const eastl::vector<eastl::string>& keys, const char* name)
		{
			return eastl::find(keys.begin(), keys.end(), name) != keys.end();
		}
		static std::filesystem::path ReadStage(const Pitaya::Serialize::DeserializeContext& shader, const char* key)
		{
			std::string text;
			if (!shader.Read(key, text) || text.empty() || text.find('\0') != std::string::npos)
				throw std::runtime_error("Invalid shader stage name.");

			return std::u8string_view(reinterpret_cast<const char8_t*>(text.data()), text.size());
		}
		static const char* GetTextureName(const Pitaya::Core::GUID& id)
		{
			if (id == Pitaya::Asset::Texture::White)
				return "White";
			if (id == Pitaya::Asset::Texture::Black)
				return "Black";
			if (id == Pitaya::Asset::Texture::FlatNormal)
				return "FlatNormal";

			throw std::runtime_error("Unsupported shader default texture.");
		}
		void ReadProperties(const Pitaya::Serialize::DeserializeContext& properties)
		{
			auto names = properties.GetAllSubKeys(true);
			if (names.size() > UINT32_MAX / 16)
				throw std::runtime_error("Too many shader properties.");

			Properties.reserve(names.size());
			for (auto& name : names)
			{
				const auto& property = properties.GetSubContext(name);
				const auto keys = property.GetAllSubKeys(true);
				auto& slot = Properties.emplace_back();
				slot.Name = std::move(name);

				eastl::string type;
				if (!property.Read("Type", type))
					throw std::runtime_error("Missing shader property type.");

				const bool hasDefault = Contains(keys, "Default");
				slot.HasRange = Contains(keys, "Range");
				if (slot.HasRange && type != "Float")
					throw std::runtime_error("Only float properties support a range.");

				if (type == "Float")
				{
					slot.Type = Pitaya::Asset::ParamType::Float;
					if (slot.HasRange)
					{
						glm::vec2 range;
						if (!property.Read("Range", range) || !std::isfinite(range.x) || !std::isfinite(range.y) || range.x >= range.y)
							throw std::runtime_error("Invalid shader property range.");

						slot.Min = range.x;
						slot.Max = range.y;
					}
					auto& value = slot.DefaultValue.x;
					value = slot.Min;
					if ((hasDefault && !property.Read("Default", value)) || !std::isfinite(value) ||
						(slot.HasRange && (value < slot.Min || value > slot.Max)))
						throw std::runtime_error("Invalid shader float default.");
				}
				else if (type == "Color" || type == "Vector" || type == "Vector4")
				{
					slot.Type = Pitaya::Asset::ParamType::Vector;
					slot.IsColor = type == "Color";
					auto& value = slot.DefaultValue;
					value = glm::vec4(slot.IsColor ? 1.0f : 0.0f);
					if ((hasDefault && !property.Read("Default", value)) || !std::isfinite(value.x) ||
						!std::isfinite(value.y) || !std::isfinite(value.z) || !std::isfinite(value.w))
						throw std::runtime_error("Invalid shader vector default.");
				}
				else if (type == "Texture2D")
				{
					slot.Type = Pitaya::Asset::ParamType::Texture;
					eastl::string value = "White";
					if (hasDefault && !property.Read("Default", value))
						throw std::runtime_error("Invalid shader texture default.");

					if (value == "White")
						slot.DefaultTexture = Pitaya::Asset::Texture::White;
					else if (value == "Black")
						slot.DefaultTexture = Pitaya::Asset::Texture::Black;
					else if (value == "FlatNormal")
						slot.DefaultTexture = Pitaya::Asset::Texture::FlatNormal;
					else
						throw std::runtime_error("Unsupported shader default texture.");
				}
				else
				{
					throw std::runtime_error("Unsupported shader property type.");
				}
			}
		}
	};
}
