#pragma once

#include<Core/Math/AABB.h>
#include<Core/Identifier/GUID.h>
#include<Core/Container/SlotMap.h>
#include<Graphic/Common/Identifier.h>
#include<Graphic/Common/MeshType.h>
#include<Graphic/Common/SubMesh.h>
#include<Asset/Common/AssetRef.h>
#include<Asset/Common/Material.h>

#include<eastl/vector.h>
#include<glm.hpp>

namespace Pitaya::Asset
{
	struct Mesh
	{
		Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle VertexArrayHandle;
		Pitaya::Core::AABB BoundingBox;

		eastl::vector<Pitaya::Graphic::SubMesh> SubMeshs;

		eastl::vector<Pitaya::Asset::AssetRef<Pitaya::Asset::Material>> Materials;
		Pitaya::Graphic::MeshType Type = Pitaya::Graphic::MeshType::Static;

		// Bone data for skinned meshes only
		uint32_t BoneCount = 0;
		eastl::vector<glm::mat4> BoneInverseMatrices;

		//Mesh 25-32
		inline static constexpr const Pitaya::Core::GUID Cube = Pitaya::Core::GUID("00000001-0000-0000-0000-000000000000");
		inline static constexpr const Pitaya::Core::GUID Sphere = Pitaya::Core::GUID("00000002-0000-0000-0000-000000000000");
		inline static constexpr const Pitaya::Core::GUID Panel = Pitaya::Core::GUID("00000003-0000-0000-0000-000000000000");
	};
}
