#pragma once

#include<Core/Math/AABB.h>
#include<Core/Identifier/GUID.h>
#include<Core/StateFlags/StateFlags.h>

#include<Graphic/Common/Identifier.h>
#include<Graphic/Common/MeshType.h>
#include<Graphic/Layout/BufferLayout.h>
#include<Graphic/Layout/BufferElement.h>
#include<Graphic/Frontend/Buffer/FrameBuffer.h>
#include<Asset/Common/Mesh.h>
#include<Asset/Common/TextureUsage.h>

#include<array>
#include<eastl/vector.h>
#include<glm.hpp>
#include<string>

namespace Pitaya::Import
{
	struct Texture2DImportResult
	{
		int Width = 0;
		int Height = 0;
		int Channels = 0;
		bool IsGenerateMipmap = true;
		bool isNearest = false;
		Pitaya::Asset::TextureUsage Usage = Pitaya::Asset::TextureUsage::Color;
		eastl::vector<uint8_t> Data; //STB加载的像素数据
		Pitaya::Core::GUID GUID;
	};
	struct TextureCubemapImportResult
	{
		std::array<int, 6> Width = {};
		std::array<int, 6> Height = {};
		std::array<int, 6> Channels = {};
		bool IsGenerateMipmap = true;
		bool isNearest = false;
		Pitaya::Asset::TextureUsage Usage = Pitaya::Asset::TextureUsage::Color;
		std::array<eastl::vector<uint8_t>, 6> Data = {}; //STB加载的像素数据
		Pitaya::Core::GUID GUID;
	};

	struct ShaderImportResult
	{
		std::string VertexSource;
		std::string FragmentSource;
		std::string GeometrySource;
		Pitaya::Core::StateFlags<Pitaya::Graphic::ShaderType> Type = Graphic::ShaderType::Empty;
		Pitaya::Core::GUID GUID;
	};

	struct MeshPreloadResult
	{
		struct MeshNodeInfo
		{
			uint32_t MeshIndex;
			glm::mat4 GlobalTransform;
		};
		struct SubMeshPreloadResult
		{
			uint32_t VertexCount = 0;
			uint32_t IndexCount = 0;
			uint32_t MaterialIndex = 0;

			bool HasNormals = false;
			bool HasUVs = false;
			bool HasTangents = false;
			bool HasBones = false;

			Pitaya::Core::AABB BoundingBox;
		};
		
		bool IsValid = false;
		bool HasBones = false; 

		Pitaya::Graphic::MeshType Type = Pitaya::Graphic::MeshType::Unknwon;

		uint32_t SubMeshCount = 0;
		eastl::vector<SubMeshPreloadResult> SubMeshPreloadResults;
		eastl::vector<Pitaya::Core::GUID> MaterialGUIDs;
		eastl::vector<MeshNodeInfo> MeshNodeInfos;

		uint32_t TotalVertexCount = 0;
		uint32_t TotalIndexCount = 0;
	};
	struct StaticMeshImportResult
	{
		Pitaya::Core::GUID GUID;
		eastl::vector<float> Vertices;							//顶点数据 VertexBuffer
		eastl::vector<uint32_t> Indices;							//索引数据 IndexBuffer
		Pitaya::Graphic::BufferLayout VertexLayout;					//顶点布局 VertexBuffer::SetLayout
		eastl::vector<Pitaya::Asset::Mesh::SubMesh> SubMeshs;
		eastl::vector<Pitaya::Core::GUID> MaterialGUIDs;
		Pitaya::Core::AABB BoundingBox;
		bool IsValid = false;
	};
	struct SkinnedMeshImportResult
	{
		Pitaya::Core::GUID GUID;
		eastl::vector<float> Vertices;
		eastl::vector<uint32_t> Indices;
		Pitaya::Graphic::BufferLayout VertexLayout;
		eastl::vector<Pitaya::Asset::Mesh::SubMesh> SubMeshs;
		eastl::vector<Pitaya::Core::GUID> MaterialGUIDs;
		Pitaya::Core::AABB BoundingBox;
		uint32_t BoneCount = 0;						
		eastl::vector<glm::mat4> BoneInverseMatrices;
		bool IsValid = false;
	};

	struct SkyBoxImportResult
	{
		int Width = 0;
		int Height = 0;
		eastl::vector<float> Data;
		Pitaya::Core::GUID GUID;
	};

	struct RenderTargetImportResult
	{
		Pitaya::Core::GUID GUID;
	};
}
