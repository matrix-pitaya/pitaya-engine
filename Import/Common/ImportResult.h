#pragma once

#include<Core/Math/AABB.h>
#include<Core/Identifier/GUID.h>
#include<Core/StateFlags/StateFlags.h>

#include<Graphic/Common/Identifier.h>
#include<Graphic/Common/MeshType.h>
#include<Graphic/Common/ShaderType.h>
#include<Graphic/Common/SubMesh.h>
#include<Graphic/Layout/BufferLayout.h>
#include<Graphic/Layout/BufferElement.h>
#include<Graphic/Frontend/Buffer/FrameBuffer.h>
#include<Graphic/Frontend/Texture/Texture2D.h>
#include<Asset/Common/TextureUsage.h>
#include<Asset/Common/MaterialParamLayout.h>

#include<array>
#include<filesystem>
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
		Pitaya::Graphic::Texture2D::AddressMode AddressMode = Pitaya::Graphic::Texture2D::AddressMode::Repeat;
		eastl::vector<uint8_t> Data; // Pixel data decoded by stb_image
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
		std::array<eastl::vector<uint8_t>, 6> Data = {}; // Pixel data decoded by stb_image for each cubemap face
		Pitaya::Core::GUID GUID;
	};

	struct ShaderImportResult
	{
		std::string VertexSource;
		std::string FragmentSource;
		std::string GeometrySource;
		Pitaya::Asset::MaterialParamLayout ParamLayout;
		Pitaya::Core::StateFlags<Pitaya::Graphic::ShaderType> Type = Graphic::ShaderType::Empty;
		Pitaya::Core::GUID GUID;
	};

	struct MaterialSource
	{
		std::string Name;
		glm::vec4 BaseColorFactor{ 1.0f };
		glm::vec4 EmissiveFactor{ 0.0f, 0.0f, 0.0f, 1.0f };
		float MetallicFactor = 0.0f;
		float RoughnessFactor = 0.5f;
		// Paths relative to the model, in PBR slot order.
		// Albedo, normal, metallic, roughness, occlusion, emissive.
		std::array<std::filesystem::path, 6> Textures = {};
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
		eastl::vector<MaterialSource> MaterialSources;
		eastl::vector<MeshNodeInfo> MeshNodeInfos;

		uint32_t TotalVertexCount = 0;
		uint32_t TotalIndexCount = 0;
	};
	struct StaticMeshImportResult
	{
		Pitaya::Core::GUID GUID;
		eastl::vector<float> Vertices;							// Vertex data for the vertex buffer
		eastl::vector<uint32_t> Indices;							// Mesh indices for the index buffer
		Pitaya::Graphic::BufferLayout VertexLayout;					// Layout passed to VertexBuffer::SetLayout
		eastl::vector<Pitaya::Graphic::SubMesh> SubMeshs;
		eastl::vector<Pitaya::Core::GUID> MaterialGUIDs;
		eastl::vector<MaterialSource> MaterialSources;
		Pitaya::Core::AABB BoundingBox;
		bool IsValid = false;
	};
	struct SkinnedMeshImportResult
	{
		Pitaya::Core::GUID GUID;
		eastl::vector<float> Vertices;
		eastl::vector<uint32_t> Indices;
		Pitaya::Graphic::BufferLayout VertexLayout;
		eastl::vector<Pitaya::Graphic::SubMesh> SubMeshs;
		eastl::vector<Pitaya::Core::GUID> MaterialGUIDs;
		eastl::vector<MaterialSource> MaterialSources;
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
        Pitaya::Graphic::FrameBufferSpecification SceneFrameBufferSpecification;
        Pitaya::Graphic::FrameBufferSpecification PingPongFrameBufferSpecification;
        Pitaya::Graphic::FrameBufferSpecification FinalFrameBufferSpecification;
	};
}
