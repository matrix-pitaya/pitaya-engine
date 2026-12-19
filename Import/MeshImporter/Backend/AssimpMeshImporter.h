#pragma once

#include<Import/MeshImporter/Frontend/MeshImporter.h>
#include<Graphic/Common/TextureSlot.h>

#include<assimp/scene.h>
#include<eastl/vector.h>
#include<string_view>
#include<string>

namespace Pitaya::Asset
{
	struct Material;
}

namespace Pitaya::Import
{
	class AssimpMeshImporter final : public MeshImporter
	{
        struct AssimpTextureInfo
        {
            aiTextureType Type;  
            uint32_t Index;      
            std::string FilePath;
            int UVIndex;         
            float BlendFactor;   
        };

	public:
		AssimpMeshImporter() = default;
		~AssimpMeshImporter()override = default;

	public:
		bool Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, Pitaya::Import::MeshPreloadResult& out) override;
		bool Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, const Pitaya::Import::MeshPreloadResult& preload, Pitaya::Import::StaticMeshImportResult& out) override;
		bool Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, const Pitaya::Import::MeshPreloadResult& preload, Pitaya::Import::SkinnedMeshImportResult& out) override;
	
	private:
		void TraverseNodes(aiNode* node, const glm::mat4& parentTransform, eastl::vector<Pitaya::Import::MeshPreloadResult::MeshNodeInfo>& outMeshInfos);
		bool ParseMaterial(const aiMaterial* aimaterial, const std::filesystem::path& matFilePath, const std::filesystem::path& modelFilePath);

	private:
		inline Pitaya::Graphic::TextureSlot AiTextureTypeToTextureUsage(aiTextureType aiType) const noexcept
		{
            switch (aiType)
            {
                // 基础色
                case aiTextureType_BASE_COLOR:
                case aiTextureType_DIFFUSE:
                    return Pitaya::Graphic::TextureSlot::Albedo;

                // 高光
                case aiTextureType_SPECULAR:
                    return Pitaya::Graphic::TextureSlot::Specular;

                // 法线
                case aiTextureType_NORMALS:
                case aiTextureType_NORMAL_CAMERA:
                    return Pitaya::Graphic::TextureSlot::Normal;

                // 金属度
                case aiTextureType_METALNESS:
                    return Pitaya::Graphic::TextureSlot::Metallic;

                // 粗糙度
                case aiTextureType_DIFFUSE_ROUGHNESS:
                    return Pitaya::Graphic::TextureSlot::Roughness;

                // 环境光遮蔽
                case aiTextureType_AMBIENT_OCCLUSION:
                case aiTextureType_LIGHTMAP:
                    return Pitaya::Graphic::TextureSlot::AmbientOcclusion;

                // 自发光 (注意：你的枚举是 Emission)
                case aiTextureType_EMISSIVE:
                case aiTextureType_EMISSION_COLOR:
                    return Pitaya::Graphic::TextureSlot::Emission;

                // 高度/位移
                case aiTextureType_HEIGHT:
                case aiTextureType_DISPLACEMENT:
                    return Pitaya::Graphic::TextureSlot::Height;

                // 遮罩 (通常用 Opacity 或 Shininess 贴图充当)
                case aiTextureType_OPACITY:
                case aiTextureType_SHININESS:
                    return Pitaya::Graphic::TextureSlot::Mask;

                default:
                    return static_cast<Pitaya::Graphic::TextureSlot>(Pitaya::Graphic::MaterialTextureSlotCount);
            }
		}
        inline std::filesystem::path GetTextureAbsolutePath(const std::filesystem::path& modelFilePath, const aiString& aiPath)
        {
            const std::string_view texPathStr(aiPath.C_Str(), aiPath.length);

            //TODO 嵌入纹理 需要单独aiScene::GetEmbeddedTexture处理
            if (texPathStr.empty() || texPathStr[0] == '*') { return std::filesystem::path(); }

            //转为 path 清理 "/" 和 "\\" 混用
            std::filesystem::path texPath(texPathStr);

            //拼接 模型所在目录 + 纹理相对路径
            std::filesystem::path modelDir = modelFilePath.parent_path();
            std::filesystem::path absoluteTexPath = modelDir / texPath;

            return absoluteTexPath;
        }
    };
}
