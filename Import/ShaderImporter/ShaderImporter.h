#pragma once

#include<Import/Common/ImportResult.h>

#include<filesystem>

namespace Pitaya::Import
{
	struct ShaderDescriptor;
	class ShaderImporter
	{
	public:
		ShaderImporter() = default;
		~ShaderImporter() = default;

	public:
		bool Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& folder, const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath, ShaderImportResult& out);
		bool Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& folder, const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath, const std::filesystem::path& geometryPath, ShaderImportResult& out);

	public:
		static bool ApplyProperties(ShaderDescriptor&& descriptor, ShaderImportResult& out);
	};
}
