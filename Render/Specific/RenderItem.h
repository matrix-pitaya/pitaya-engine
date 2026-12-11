#pragma once

#include<Core/Asset/AssetRef.h>
#include<Core/StateFlags/StateFlags.h>
#include<Render/Common/RenderLayer.h>
#include<Asset/Common/Material.h>
#include<Asset/Common/Mesh.h>
#include<Asset/Common/Texture.h>

#include<glm.hpp>
#include<cstdint>
#include<utility>
#include<vector>

namespace Pitaya::Render
{
    struct MeshRenderSnapshot
    {
        bool Valid = false;
        Pitaya::Core::SlotMap<Pitaya::GPU::VertexArray>::Handle VertexArrayHandle;
        Pitaya::Asset::Mesh::SubMesh SubMesh;
        Pitaya::Core::AABB BoundingBox;
        std::vector<glm::mat4> BoneInverseMatrices;
    };

    struct MaterialRenderSnapshot
    {
        bool Valid = false;
        Pitaya::Core::SlotMap<Pitaya::GPU::Shader>::Handle ShaderHandle;
        Pitaya::Asset::MaterialParamLayout ParamLayout;
        std::vector<float> FloatParams;
        std::vector<glm::vec4> VectorParams;
        std::vector<Pitaya::Core::SlotMap<Pitaya::GPU::Texture2D>::Handle> Texture2DHandles;
        Pitaya::Render::RenderQueue RenderQueue = Pitaya::Render::RenderQueue::Geometry;
        uint32_t SortId = 0;
        uint8_t DrawOrder = 0;
        bool DepthTest = true;
        bool Blend = false;
        bool CullFace = true;
    };

    inline bool CaptureMeshRenderSnapshot(
        const Pitaya::Core::AssetRef<Pitaya::Asset::Mesh>& asset,
        uint32_t subMeshIndex, MeshRenderSnapshot& outSnapshot)
    {
        MeshRenderSnapshot snapshot;
        const bool captured = asset.Read(
            [&snapshot, subMeshIndex](const Pitaya::Asset::Mesh& mesh)
            {
                if (subMeshIndex >= mesh.SubMeshs.size()) { return; }
                if (!mesh.VertexArrayHandle) { return; }

                snapshot.Valid = true;
                snapshot.VertexArrayHandle = mesh.VertexArrayHandle;
                snapshot.SubMesh = mesh.SubMeshs[subMeshIndex];
                snapshot.BoundingBox = mesh.BoundingBox;
                snapshot.BoneInverseMatrices = mesh.BoneInverseMatrices;
            });
        if (!captured || !snapshot.Valid) { return false; }
        outSnapshot = std::move(snapshot);
        return true;
    }

    inline bool CaptureMaterialRenderSnapshot(
        const Pitaya::Core::AssetRef<Pitaya::Asset::Material>& asset,
        MaterialRenderSnapshot& outSnapshot)
    {
        MaterialRenderSnapshot snapshot;
        Pitaya::Core::AssetRef<Pitaya::Asset::Shader> shader;
        std::vector<Pitaya::Core::AssetRef<Pitaya::Asset::Texture>> textures;
        const bool captured = asset.Read(
            [&snapshot, &shader, &textures](const Pitaya::Asset::Material& material)
            {
                shader = material.Shader;
                textures = material.Textures;
                snapshot.FloatParams = material.FloatParams;
                snapshot.VectorParams = material.VectorParams;
                snapshot.RenderQueue = material.RenderQueue;
                snapshot.SortId = material.SortId;
                snapshot.DrawOrder = material.DrawOrder;
                snapshot.DepthTest = material.DepthTest;
                snapshot.Blend = material.Blend;
                snapshot.CullFace = material.CullFace;
            });
        if (!captured || !shader) { return false; }

        if (!shader.Read(
            [&snapshot](const Pitaya::Asset::Shader& shaderData)
            {
                snapshot.ShaderHandle = shaderData.ShaderHandle;
                snapshot.ParamLayout = shaderData.ParamLayout;
            }) || !snapshot.ShaderHandle)
        {
            return false;
        }

        snapshot.Texture2DHandles.resize(textures.size());
        for (size_t index = 0; index < textures.size(); ++index)
        {
            textures[index].Read(
                [&snapshot, index](const Pitaya::Asset::Texture& texture)
                {
                    if (texture.Type == Pitaya::GPU::TextureType::Texture2D)
                    {
                        snapshot.Texture2DHandles[index] = texture.Texture2DHandle;
                    }
                });
        }

        snapshot.Valid = true;
        outSnapshot = std::move(snapshot);
        return true;
    }

	struct RenderItem
	{
        MeshRenderSnapshot Mesh;
        MaterialRenderSnapshot Material;
		Pitaya::Core::StateFlags<Pitaya::Render::RenderLayer> LayerMask;
		glm::mat4 Model;
		uint32_t SubMeshIndex = 0;
		bool EnableShadowCast = true;
		bool ReceiveShadow = true;
	};
}
