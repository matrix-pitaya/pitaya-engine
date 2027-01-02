#pragma once

#include<Import/Common/ImportResult.h>

#include<filesystem>
#include<variant>

namespace Pitaya::Import
{ 
	class MeshImporter
	{
	public:
		MeshImporter() = default;
		virtual ~MeshImporter() = default;

	public:
		// Mesh imports reset the output, which may own the input GUID. Snapshot it before the reset.
		virtual bool Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, std::variant<StaticMeshImportResult, SkinnedMeshImportResult>& out) = 0;
		virtual bool Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& file, MeshPreloadResult& out) = 0;
		virtual bool Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, const MeshPreloadResult& preload, StaticMeshImportResult& out) = 0;
		virtual bool Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, const MeshPreloadResult& preload, SkinnedMeshImportResult& out) = 0;
	};
}
