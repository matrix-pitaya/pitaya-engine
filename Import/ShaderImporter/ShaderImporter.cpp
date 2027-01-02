#include<Import/ShaderImporter/ShaderImporter.h>
#include<Import/Common/ShaderDescriptor.h>
#include<Graphic/Frontend/Shader/Shader.h>
#include<Core/Utils/Path.h>
#include<IO/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>
#include<climits>
#include<format>
#include<string_view>
#include<utility>

namespace
{
	bool ReadShaderStage(const std::filesystem::path& path, std::string& source)
	{
		if (Pitaya::IO::ReadText(path, source, INT_MAX) != Pitaya::IO::FileResult::Success)
		{
			Pitaya::Log::Error("Failed to read shader stage: {}", Pitaya::Core::ToUTF8(path));
			return false;
		}
		return !source.empty();
	}
	bool IsPropertyName(std::string_view name)
	{
		constexpr std::string_view letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_";
		return !name.empty() && letters.find(name.front()) != std::string_view::npos &&
			name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_0123456789") == std::string_view::npos;
	}
	std::string GenerateAccessors(const Pitaya::Asset::MaterialParamLayout& layout)
	{
		std::string code = "layout(std430, binding = 4) readonly buffer PitayaMaterialBuffer { float PitayaData[]; };\n";
		for (const auto& slot : layout.Slots)
		{
			const auto index = slot.Offset / 4;
			switch (slot.Type)
			{
				case Pitaya::Asset::ParamType::Float:
					code += std::format("float Pitaya_{}(uint offset) {{ return PitayaData[offset / 4u + {}u]; }}\n", slot.Name.c_str(), index);
					break;

				case Pitaya::Asset::ParamType::Vector:
					code += std::format("vec4 Pitaya_{}(uint offset) {{ uint i = offset / 4u + {}u; return vec4(PitayaData[i], PitayaData[i+1u], PitayaData[i+2u], PitayaData[i+3u]); }}\n", slot.Name.c_str(), index);
					break;

				case Pitaya::Asset::ParamType::Texture:
					code += std::format("uvec2 Pitaya_{}(uint offset) {{ uint i = offset / 4u + {}u; return floatBitsToUint(vec2(PitayaData[i], PitayaData[i+1u])); }}\n", slot.Name.c_str(), index);
					break;

				default:
					break;
			}
		}
		return code;
	}
	bool ExpandMaterialInclude(std::string& source, const std::string& code, bool& used)
	{
		constexpr std::string_view marker = "#include <Pitaya/Material.glsl>";
		size_t position = std::string::npos;
		for (size_t start = 0; start < source.size();)
		{
			const size_t end = source.find('\n', start);
			const auto line = std::string_view(source).substr(start, end - start);
			const auto first = line.find_first_not_of(" \t");
			if (first != std::string_view::npos && line.substr(first).starts_with(marker))
			{
				if (position != std::string::npos || line.find_first_not_of(" \t\r", first + marker.size()) != std::string_view::npos)
					return false;

				position = start + first;
			}
			if (end == std::string::npos)
				break;

			start = end + 1;
		}
		if (position != std::string::npos)
		{
			source.replace(position, marker.size(), code);
			used = true;
		}
		return true;
	}
}

bool Pitaya::Import::ShaderImporter::ApplyProperties(ShaderDescriptor&& descriptor, ShaderImportResult& out)
{
	out.ParamLayout = {};
	if (descriptor.Properties.empty())
		return true;

	Pitaya::Asset::MaterialParamLayout layout;
	layout.Name = std::move(descriptor.Name);
	layout.Slots = std::move(descriptor.Properties);
	for (auto& slot : layout.Slots)
	{
		if (!IsPropertyName(std::string_view(slot.Name.data(), slot.Name.size())))
			return false;

		switch (slot.Type)
		{
			case Pitaya::Asset::ParamType::Float:
				slot.Index = layout.FloatCount++;
				slot.Size = 4;
				break;

			case Pitaya::Asset::ParamType::Vector:
				slot.Index = layout.VectorCount++;
				slot.Size = 16;
				break;

			case Pitaya::Asset::ParamType::Texture:
				slot.Index = layout.TextureCount++;
				slot.Size = 8;
				break;

			default:
				return false;
		}

		// CPU packing and generated GLSL use the same naturally aligned byte offset.
		slot.Offset = (layout.TotalBytes + slot.Size - 1) & ~(slot.Size - 1);
		layout.TotalBytes = slot.Offset + slot.Size;
	}

	layout.TotalBytes = (layout.TotalBytes + 15u) & ~15u;
	const auto code = GenerateAccessors(layout);
	bool used = false;
	if (!ExpandMaterialInclude(out.VertexSource, code, used) || !ExpandMaterialInclude(out.FragmentSource, code, used) ||
		!ExpandMaterialInclude(out.GeometrySource, code, used) || !used)
		return false;

	out.ParamLayout = std::move(layout);
	return true;
}
bool Pitaya::Import::ShaderImporter::Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& folder, const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath, Pitaya::Import::ShaderImportResult& out)
{
	if (vertexPath.empty() || fragmentPath.empty())
	{
		Pitaya::Log::Error("Missing shader stage for {} in {}", guid.ToString(), Pitaya::Core::ToUTF8(folder));
		return false;
	}

	if (!ReadShaderStage(vertexPath, out.VertexSource) || !ReadShaderStage(fragmentPath, out.FragmentSource))
		return false;

	out.GeometrySource.clear();
	out.GUID = guid;
	out.Type = Pitaya::Graphic::Shader::VF;
	return true;
}
bool Pitaya::Import::ShaderImporter::Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& folder, const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath, const std::filesystem::path& geometryPath, Pitaya::Import::ShaderImportResult& out)
{
	if (geometryPath.empty())
	{
		Pitaya::Log::Error("Missing geometry shader for {} in {}", guid.ToString(), Pitaya::Core::ToUTF8(folder));
		return false;
	}

	if (!Import(guid, folder, vertexPath, fragmentPath, out) || !ReadShaderStage(geometryPath, out.GeometrySource))
		return false;

	out.Type = Pitaya::Graphic::Shader::VFG;
	return true;
}

