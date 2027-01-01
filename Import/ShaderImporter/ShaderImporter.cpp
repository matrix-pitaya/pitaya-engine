#include<Import/ShaderImporter/ShaderImporter.h>
#include<Graphic/Frontend/Shader/Shader.h>
#include<Core/Utils/Path.h>
#include<IO/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>
#include<climits>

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
}

bool Pitaya::Import::ShaderImporter::Import(Pitaya::Core::GUID guid, const std::filesystem::path& folder, const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath, Pitaya::Import::ShaderImportResult& out)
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
bool Pitaya::Import::ShaderImporter::Import(Pitaya::Core::GUID guid, const std::filesystem::path& folder, const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath, const std::filesystem::path& geometryPath, Pitaya::Import::ShaderImportResult& out)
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

