#pragma once

#include<Import/MeshImporter/Frontend/MeshImporter.h>
#include<assimp/scene.h>
#include<eastl/vector.h>

namespace Pitaya::Import
{
	class AssimpMeshImporter final : public MeshImporter
	{
	public:
		AssimpMeshImporter() = default;
		~AssimpMeshImporter() override = default;

	public:
		bool Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, std::variant<StaticMeshImportResult, SkinnedMeshImportResult>& out) override;
		bool Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& file, Pitaya::Import::MeshPreloadResult& out) override;
		bool Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, const Pitaya::Import::MeshPreloadResult& preload, Pitaya::Import::StaticMeshImportResult& out) override;
		bool Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, const Pitaya::Import::MeshPreloadResult& preload, Pitaya::Import::SkinnedMeshImportResult& out) override;
	
	private:
		bool ReadMetadata(const aiScene* scene, MeshPreloadResult& out);
		template<typename Preload>
		bool ReadMesh(const Pitaya::Core::GUID& guid, const aiScene* scene, Preload&& preload, StaticMeshImportResult& out);
		template<typename Preload>
		bool ReadMesh(const Pitaya::Core::GUID& guid, const aiScene* scene, Preload&& preload, SkinnedMeshImportResult& out);
		void TraverseNodes(aiNode* node, const glm::mat4& parentTransform, eastl::vector<Pitaya::Import::MeshPreloadResult::MeshNodeInfo>& outMeshInfos);
	};
}
