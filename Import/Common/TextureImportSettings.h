#pragma once

#include<Asset/Common/TextureUsage.h>
#include<Graphic/Frontend/Texture/Texture2D.h>
#include<Serialize/Serializable.h>
#include<stdexcept>
#include<string>

namespace Pitaya::Import
{
	struct TextureImportSettings final : public Pitaya::Serialize::Serializable
	{
		Pitaya::Asset::TextureUsage Usage = Pitaya::Asset::TextureUsage::Color;
		bool GenerateMipmap = true;
		bool Nearest = false;
		Pitaya::Graphic::Texture2D::AddressMode AddressMode = Pitaya::Graphic::Texture2D::AddressMode::Repeat;

	public:
		void Serialize(Pitaya::Serialize::SerializeContext& context) const override
		{
			auto& texture = context.GetSubContext("Texture");
			texture.Write("Usage", Usage == Pitaya::Asset::TextureUsage::Linear ? "Linear" : "Color");
			texture.Write("GenerateMipmap", GenerateMipmap);
			texture.Write("Filter", Nearest ? "Nearest" : "Linear");
			texture.Write("AddressMode", AddressMode == Pitaya::Graphic::Texture2D::AddressMode::Repeat ? "Repeat" : "ClampToEdge");
		}
		void Deserialize(const Pitaya::Serialize::DeserializeContext& context) override
		{
			if (!context.HasSubContext("Texture") || context.GetAllSubKeys().size() != 1)
				throw std::runtime_error("Expected a Texture section.");

			const auto& texture = context.GetSubContext("Texture");
			TextureImportSettings settings;
			std::string value;
			size_t count = 0;
			if (texture.Read("Usage", value))
			{
				if (value != "Color" && value != "Linear")
					throw std::runtime_error("Texture Usage must be Color or Linear.");
				settings.Usage = value == "Linear" ? Pitaya::Asset::TextureUsage::Linear : Pitaya::Asset::TextureUsage::Color;
				++count;
			}
			if (texture.Read("GenerateMipmap", settings.GenerateMipmap))
				++count;
			if (texture.Read("Filter", value))
			{
				if (value != "Nearest" && value != "Linear")
					throw std::runtime_error("Texture Filter must be Nearest or Linear.");
				settings.Nearest = value == "Nearest";
				++count;
			}
			if (texture.Read("AddressMode", value))
			{
				if (value != "Repeat" && value != "ClampToEdge")
					throw std::runtime_error("Texture AddressMode must be Repeat or ClampToEdge.");
				settings.AddressMode = value == "Repeat" ? Pitaya::Graphic::Texture2D::AddressMode::Repeat : Pitaya::Graphic::Texture2D::AddressMode::ClampToEdge;
				++count;
			}
			if (!count || count != texture.GetAllSubKeys().size())
				throw std::runtime_error("Empty, duplicate or unknown texture import setting.");
			*this = settings;
		}
	};
}
