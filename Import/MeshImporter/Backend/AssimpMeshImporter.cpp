#include<Import/MeshImporter/Backend/AssimpMeshImporter.h>
#include<Import/Common/MeshVertex.h>
#include<Core/Utils/Path.h>
#include<IO/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>

#if defined(PITAYA_PLATFORM_WINDOWS)
// Keep Assimp::IOSystem method names intact in both the interface and its overrides.
#undef CreateDirectory
#undef DeleteFile
#endif

#include<Assimp/Importer.hpp>
#include<Assimp/MemoryIOWrapper.h>
#include<Assimp/Scene.h>
#include<Assimp/Postprocess.h>

#include<eastl/vector.h>
#include<eastl/string_view.h>
#include<eastl/unordered_map.h>
#include<glm.hpp>
#include<gtc/type_ptr.hpp>
#include<algorithm>
#include<string>
#include<string_view>
#include<utility>

namespace
{
    std::filesystem::path DecodeAssimpPath(std::string_view name)
    {
        try
        {
            return std::u8string(name.begin(), name.end());
        }
        catch (const std::system_error&)
        {
            return {};
        }
    }
    Pitaya::Import::MaterialSource ReadMaterial(const aiMaterial& material)
    {
        Pitaya::Import::MaterialSource source;
        aiString name;
        if (material.Get(AI_MATKEY_NAME, name) != AI_SUCCESS || !name.length || std::string_view(name.C_Str()) == AI_DEFAULT_MATERIAL_NAME)
            return source;

        source.Name.assign(name.C_Str(), name.length);
        aiColor4D color;
        if (material.Get(AI_MATKEY_BASE_COLOR, color) == AI_SUCCESS || material.Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
            source.BaseColorFactor = glm::vec4(color.r, color.g, color.b, color.a);
        if (material.Get(AI_MATKEY_COLOR_EMISSIVE, color) == AI_SUCCESS)
            source.EmissiveFactor = glm::vec4(color.r, color.g, color.b, color.a);
        material.Get(AI_MATKEY_METALLIC_FACTOR, source.MetallicFactor);
        material.Get(AI_MATKEY_ROUGHNESS_FACTOR, source.RoughnessFactor);

        const auto read = [&](size_t slot, aiTextureType type)
            {
                aiString path;
                if (source.Textures[slot].empty() && material.GetTexture(type, 0, &path) == AI_SUCCESS &&
                    path.length && path.C_Str()[0] != '*')
                    source.Textures[slot] = DecodeAssimpPath(std::string_view(path.C_Str(), path.length));
            };
        read(0, aiTextureType_BASE_COLOR);
        read(0, aiTextureType_DIFFUSE);
        read(1, aiTextureType_NORMALS);
        read(1, aiTextureType_HEIGHT);
        read(2, aiTextureType_METALNESS);
        read(3, aiTextureType_DIFFUSE_ROUGHNESS);
        read(4, aiTextureType_AMBIENT_OCCLUSION);
        read(4, aiTextureType_LIGHTMAP);
        read(5, aiTextureType_EMISSIVE);
        return source;
    }

    class MeshIOSystem final : public Assimp::IOSystem
    {
    private:
        class Stream final : public Assimp::MemoryIOStream
        {
        public:
            // Assimp borrows the bytes. Moving the vector preserves its buffer for the stream's lifetime.
            explicit Stream(eastl::vector<std::byte>&& bytes)
                : Assimp::MemoryIOStream(reinterpret_cast<const uint8_t*>(bytes.data()), bytes.size(), false),
                  data(std::move(bytes)) {}

        private:
            eastl::vector<std::byte> data;
        };

    public:
        explicit MeshIOSystem(const std::filesystem::path& source)
            : source(source) {}

    public:
        bool Exists(const char* file) const override
        {
            const auto path = Pitaya::IO::ResolveDependency(source, DecodeAssimpPath(file));
            return !path.empty() && Pitaya::IO::IsFile(path);
        }
        char getOsSeparator() const override
        {
            return '/';
        }
        Assimp::IOStream* Open(const char* file, const char* mode) override
        {
            const std::string_view access(mode);
            if (access != "r" && access != "rb" && access != "rt")
                return nullptr;

            const auto path = Pitaya::IO::ResolveDependency(source, DecodeAssimpPath(file));
            eastl::vector<std::byte> bytes;
            if (path.empty() || Pitaya::IO::ReadBinary(path, bytes) != Pitaya::IO::FileResult::Success || bytes.empty())
                return nullptr;

            return new Stream(std::move(bytes));
        }
        void Close(Assimp::IOStream* stream) override
        {
            delete stream;
        }
        bool CreateDirectory(const std::string&) override
        {
            return false;
        }
        bool ChangeDirectory(const std::string&) override
        {
            return false;
        }
        bool DeleteFile(const std::string&) override
        {
            return false;
        }

    private:
        std::filesystem::path source;
    };

    constexpr unsigned int ImportFlags = aiProcess_Triangulate | aiProcess_ValidateDataStructure |
        aiProcess_JoinIdenticalVertices | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace |
        aiProcess_GenUVCoords | aiProcess_FlipUVs | aiProcess_LimitBoneWeights;

    const aiScene* ReadScene(Assimp::Importer& importer, const std::filesystem::path& file)
    {
        const auto source = Pitaya::IO::IsVirtualPath(file) ? file : Pitaya::Core::NormalizePath(file);
        if (source.empty())
            return nullptr;

        auto name = Pitaya::Core::ToUTF8(source);
        std::replace(name.begin(), name.end(), '\\', '/');
        // The importer owns its handler and uses it for both the model and external dependencies.
        importer.SetIOHandler(new MeshIOSystem(source));
        const auto* scene = importer.ReadFile(name, ImportFlags);
        if (scene && scene->mRootNode && !(scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE))
            return scene;

        Pitaya::Log::Error("Assimp import failed for {}: {}", name, importer.GetErrorString());
        return nullptr;
    }
    bool MatchesPreload(const aiScene& scene, const Pitaya::Import::MeshPreloadResult& preload, size_t vertexSize)
    {
        if (!preload.IsValid || preload.SubMeshCount != preload.MeshNodeInfos.size() ||
            preload.SubMeshCount != preload.SubMeshPreloadResults.size() || scene.mNumMaterials != preload.MaterialGUIDs.size())
            return false;

        uint64_t vertices = 0;
        uint64_t indices = 0;
        for (size_t i = 0; i < preload.SubMeshCount; ++i)
        {
            const auto index = preload.MeshNodeInfos[i].MeshIndex;
            if (index >= scene.mNumMeshes)
                return false;

            const auto& mesh = *scene.mMeshes[index];
            const auto& sub = preload.SubMeshPreloadResults[i];
            if (mesh.mNumVertices != sub.VertexCount || mesh.mNumFaces * 3ull != sub.IndexCount ||
                mesh.mMaterialIndex != sub.MaterialIndex || mesh.HasBones() != sub.HasBones)
                return false;

            vertices += sub.VertexCount;
            indices += sub.IndexCount;
        }

        return vertices == preload.TotalVertexCount && indices == preload.TotalIndexCount &&
            vertices <= UINT32_MAX / vertexSize && indices <= UINT32_MAX / sizeof(uint32_t);
    }
}

bool Pitaya::Import::AssimpMeshImporter::Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, std::variant<StaticMeshImportResult, SkinnedMeshImportResult>& out)
{
    out = {};
    // Keep one scene alive through material discovery and geometry extraction.
    Assimp::Importer importer;
    const auto* scene = ReadScene(importer, file);
    MeshPreloadResult preload;
    if (!scene || !ReadMetadata(scene, preload)) { return false; }

    if (preload.HasBones)
        return ReadMesh(guid, scene, std::move(preload), out.emplace<SkinnedMeshImportResult>());

    return ReadMesh(guid, scene, std::move(preload), std::get<StaticMeshImportResult>(out));
}
bool Pitaya::Import::AssimpMeshImporter::Import(Pitaya::Core::GUID, const std::filesystem::path& file, Pitaya::Import::MeshPreloadResult& out)
{
    out = {};
    Assimp::Importer importer;
    const auto* scene = ReadScene(importer, file);
    return scene && ReadMetadata(scene, out);
}
bool Pitaya::Import::AssimpMeshImporter::ReadMetadata(const aiScene* scene, MeshPreloadResult& out)
{
    TraverseNodes(scene->mRootNode, glm::mat4(1.0f), out.MeshNodeInfos);

    if (out.MeshNodeInfos.empty() || out.MeshNodeInfos.size() > UINT32_MAX)
        return false;

    out.SubMeshCount = static_cast<uint32_t>(out.MeshNodeInfos.size());
    out.SubMeshPreloadResults.reserve(out.SubMeshCount);

    // Preserve the original material indices. AssetHub resolves references after import.
    out.MaterialGUIDs.resize(scene->mNumMaterials);
    out.MaterialSources.reserve(scene->mNumMaterials);
    for (uint32_t i = 0; i < scene->mNumMaterials; ++i)
        out.MaterialSources.emplace_back(ReadMaterial(*scene->mMaterials[i]));

    for (uint32_t i = 0; i < out.SubMeshCount; i++)
    {
        const auto& currentNodeInfo = out.MeshNodeInfos[i];
        if (currentNodeInfo.MeshIndex >= scene->mNumMeshes)
            return false;
        const aiMesh* currentAiMesh = scene->mMeshes[currentNodeInfo.MeshIndex];
        if (currentAiMesh->mNumVertices > UINT32_MAX - out.TotalVertexCount ||
            currentAiMesh->mNumFaces > (UINT32_MAX - out.TotalIndexCount) / 3 ||
            currentAiMesh->mMaterialIndex >= scene->mNumMaterials)
            return false;

        Pitaya::Import::MeshPreloadResult::SubMeshPreloadResult currentSubPreload;

        currentSubPreload.VertexCount = currentAiMesh->mNumVertices;
        currentSubPreload.IndexCount = currentAiMesh->mNumFaces * 3;
        currentSubPreload.MaterialIndex = currentAiMesh->mMaterialIndex;
        currentSubPreload.HasNormals = currentAiMesh->HasNormals();
        currentSubPreload.HasUVs = currentAiMesh->HasTextureCoords(0);
        currentSubPreload.HasTangents = currentAiMesh->HasTangentsAndBitangents();
        currentSubPreload.HasBones = currentAiMesh->HasBones();

        glm::vec3 boundingMin = glm::vec3(FLT_MAX);
        glm::vec3 boundingMax = glm::vec3(-FLT_MAX);
        for (uint32_t v = 0; v < currentAiMesh->mNumVertices; v++)
        {
            const aiVector3D& vertexPos = currentAiMesh->mVertices[v];
            glm::vec4 localPos = glm::vec4(vertexPos.x, vertexPos.y, vertexPos.z, 1.0f);
            glm::vec4 worldPos = currentNodeInfo.GlobalTransform * localPos;
            boundingMin.x = std::min(boundingMin.x, worldPos.x);
            boundingMin.y = std::min(boundingMin.y, worldPos.y);
            boundingMin.z = std::min(boundingMin.z, worldPos.z);
            boundingMax.x = std::max(boundingMax.x, worldPos.x);
            boundingMax.y = std::max(boundingMax.y, worldPos.y);
            boundingMax.z = std::max(boundingMax.z, worldPos.z);
        }
        currentSubPreload.BoundingBox.Min = boundingMin;
        currentSubPreload.BoundingBox.Max = boundingMax;

        if (currentSubPreload.HasBones)
        {
            out.HasBones = true;
        }

        out.TotalVertexCount += currentSubPreload.VertexCount;
        out.TotalIndexCount += currentSubPreload.IndexCount;
        out.SubMeshPreloadResults.emplace_back(std::move(currentSubPreload));
    }

    out.Type = out.HasBones ? Pitaya::Graphic::MeshType::SkinnedMesh : Pitaya::Graphic::MeshType::Static;
    out.IsValid = true;
    return true;
}
bool Pitaya::Import::AssimpMeshImporter::Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, const Pitaya::Import::MeshPreloadResult& preload, Pitaya::Import::StaticMeshImportResult& out)
{
    out = {};
    Assimp::Importer importer;
    const auto* scene = ReadScene(importer, file);
    return scene && ReadMesh(guid, scene, preload, out);
}
template<typename Preload>
bool Pitaya::Import::AssimpMeshImporter::ReadMesh(Pitaya::Core::GUID guid, const aiScene* scene, Preload&& preload, StaticMeshImportResult& out)
{
    if (preload.Type != Pitaya::Graphic::MeshType::Static || !MatchesPreload(*scene, preload, sizeof(StaticMeshVertex)))
        return false;

    out.GUID = guid;
    out.SubMeshs.reserve(preload.SubMeshCount);

    // Shader 中统一写: layout(location=0) in vec3 Pos; ... layout(location=3) in vec4 Tan;
    out.VertexLayout = {
        { Pitaya::Graphic::ShaderVariableType::Float3, 0 },     // Position
        { Pitaya::Graphic::ShaderVariableType::Float3, 1 },     // Normal
        { Pitaya::Graphic::ShaderVariableType::Float2, 2 },     // UV
        { Pitaya::Graphic::ShaderVariableType::Float4, 3 }};    // Tangent

    // 计算包围盒初始值
    out.BoundingBox.Min = glm::vec3(FLT_MAX);
    out.BoundingBox.Max = glm::vec3(-FLT_MAX);

    // StaticMeshVertex 大小为 12 个 float
    const uint32_t strideFloats = sizeof(StaticMeshVertex) / sizeof(float);

    out.Vertices.resize(preload.TotalVertexCount * strideFloats);
    out.Indices.resize(preload.TotalIndexCount);

    // 获取强类型指针，方便操作
    StaticMeshVertex* vertexBufferPtr = reinterpret_cast<StaticMeshVertex*>(out.Vertices.data());
    uint32_t* indexBufferPtr = out.Indices.data();

    // 填充数据
    uint32_t globalVertexOffset = 0;
    uint32_t globalIndexOffset = 0;
    for (uint32_t i = 0; i < preload.SubMeshCount; i++)
    {
        const auto& currentSubPreload = preload.SubMeshPreloadResults[i];
        const auto& currentNodeInfo = preload.MeshNodeInfos[i];

        // 安全检查：索引是否越界
        const aiMesh* currentAiMesh = scene->mMeshes[currentNodeInfo.MeshIndex];

        // 填充 SubMesh 信息
        Pitaya::Graphic::SubMesh subInfo;
        subInfo.BaseVertex = globalVertexOffset;
        subInfo.BaseIndex = globalIndexOffset;
        subInfo.MaterialIndex = currentAiMesh->mMaterialIndex;
        subInfo.IndexCount = currentSubPreload.IndexCount;
        subInfo.BoundingBox = currentSubPreload.BoundingBox;
        const glm::mat4& meshGlobalTransform = currentNodeInfo.GlobalTransform;
        glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(meshGlobalTransform)));
        for (uint32_t v = 0; v < currentSubPreload.VertexCount; v++)
        {
            // 当前顶点引用
            StaticMeshVertex& vert = vertexBufferPtr[globalVertexOffset + v];

            // Position
            const aiVector3D& aiPos = currentAiMesh->mVertices[v];
            glm::vec4 localPos(aiPos.x, aiPos.y, aiPos.z, 1.0f);
            vert.Position = glm::vec3(meshGlobalTransform * localPos);

            // 更新包围盒
            out.BoundingBox.Min = glm::min(out.BoundingBox.Min, vert.Position);
            out.BoundingBox.Max = glm::max(out.BoundingBox.Max, vert.Position);

            // Normal (若无，默认指向上方)
            if (currentAiMesh->HasNormals())
            {
                const aiVector3D& aiNorm = currentAiMesh->mNormals[v];
                // 变换并归一化
                vert.Normal = glm::normalize(normalMatrix * glm::vec3(aiNorm.x, aiNorm.y, aiNorm.z));
            }
            else
            {
                vert.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
            }

            // UV (只取第一层 UV，若无则填 0)
            if (currentAiMesh->HasTextureCoords(0))
            {
                vert.UV = glm::vec2(currentAiMesh->mTextureCoords[0][v].x, currentAiMesh->mTextureCoords[0][v].y);
            }
            else
            {
                vert.UV = glm::vec2(0.0f, 0.0f);
            }

            // Tangent (若无，默认填 0)
            if (currentAiMesh->HasTangentsAndBitangents() && currentAiMesh->HasNormals())
            {
                const aiVector3D& aiTan = currentAiMesh->mTangents[v];
                const aiVector3D& aiBiTan = currentAiMesh->mBitangents[v];
                const aiVector3D& aiNorm = currentAiMesh->mNormals[v]; // 原始法线用于计算手性

                // 变换到世界空间
                glm::vec3 T = glm::normalize(normalMatrix * glm::vec3(aiTan.x, aiTan.y, aiTan.z));
                glm::vec3 B = glm::normalize(normalMatrix * glm::vec3(aiBiTan.x, aiBiTan.y, aiBiTan.z));
                glm::vec3 N = glm::normalize(normalMatrix * glm::vec3(aiNorm.x, aiNorm.y, aiNorm.z)); // 重新计算一次N以确保系一致

                // 计算 Handedness (W 分量)
                // Det(T, B, N) < 0 表示由左手系变成了右手系(或反之)，通常用于处理镜像 UV
                float handedness = (glm::dot(glm::cross(N, T), B) < 0.0f) ? -1.0f : 1.0f;

                vert.Tangent = glm::vec4(T, handedness);
            }
            else
            {
                vert.Tangent = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
            }
        }
        for (uint32_t f = 0; f < currentAiMesh->mNumFaces; f++)
        {
            const aiFace& face = currentAiMesh->mFaces[f];
            if (face.mNumIndices != 3)
                return false;
            for (uint32_t j = 0; j < face.mNumIndices; j++)
            {
                indexBufferPtr[globalIndexOffset + f * 3 + j] = face.mIndices[j];
            }
        }
        out.SubMeshs.emplace_back(std::move(subInfo));

        globalVertexOffset += currentSubPreload.VertexCount;
        globalIndexOffset += currentSubPreload.IndexCount;
    }

    out.MaterialGUIDs = std::forward<Preload>(preload).MaterialGUIDs;
    out.MaterialSources = std::forward<Preload>(preload).MaterialSources;
    out.IsValid = true;
    return true;
}
bool Pitaya::Import::AssimpMeshImporter::Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, const Pitaya::Import::MeshPreloadResult& preload, Pitaya::Import::SkinnedMeshImportResult& out)
{
    out = {};
    Assimp::Importer importer;
    const auto* scene = ReadScene(importer, file);
    return scene && ReadMesh(guid, scene, preload, out);
}
template<typename Preload>
bool Pitaya::Import::AssimpMeshImporter::ReadMesh(Pitaya::Core::GUID guid, const aiScene* scene, Preload&& preload, SkinnedMeshImportResult& out)
{
    if (preload.Type != Pitaya::Graphic::MeshType::SkinnedMesh || !MatchesPreload(*scene, preload, sizeof(SkinnedMeshVertex)))
        return false;

    // 定义固定布局 (Fixed Layout) - Skinned
    out.GUID = guid;
    out.VertexLayout = {
        { Pitaya::Graphic::ShaderVariableType::Float3, 0 },         // Position
        { Pitaya::Graphic::ShaderVariableType::Float3, 1 },         // Normal
        { Pitaya::Graphic::ShaderVariableType::Float2, 2 },         // UV
        { Pitaya::Graphic::ShaderVariableType::Float4, 3 },         // Tangent
        { Pitaya::Graphic::ShaderVariableType::Float4, 4, true },   // Weights (Normalized)
        { Pitaya::Graphic::ShaderVariableType::Float4, 5 }};          // Indices (存储在float buffer中)
        // 注意：如果是 Int4，通常需要单独的整数 Buffer，但这里复用 Vertices(float vector)，
        // 所以 Layout 建议配合 Float4 使用，或者 Shader 侧做 float->int 转换。

    // 计算包围盒初始值
    out.BoundingBox.Min = glm::vec3(FLT_MAX);
    out.BoundingBox.Max = glm::vec3(-FLT_MAX);

    // SkinnedVertex 大小为 20 floats
    const uint32_t strideFloats = sizeof(SkinnedMeshVertex) / sizeof(float);
    out.Vertices.resize(preload.TotalVertexCount * strideFloats);
    out.Indices.resize(preload.TotalIndexCount);

    out.SubMeshs.reserve(preload.SubMeshCount);
    out.BoneInverseMatrices.reserve(100); // 预估骨骼数量

    // 获取指针方便操作
    SkinnedMeshVertex* vertexBufferPtr = reinterpret_cast<SkinnedMeshVertex*>(out.Vertices.data());
    uint32_t* indexBufferPtr = out.Indices.data();

    uint32_t globalVertexOffset = 0;
    uint32_t globalIndexOffset = 0;

    // The Assimp scene owns the bone names throughout this import.
    eastl::unordered_map<eastl::string_view, uint32_t> boneNameToIdMap;
    for (uint32_t i = 0; i < preload.SubMeshCount; i++)
    {
        const auto& currentSubPreload = preload.SubMeshPreloadResults[i];
        const auto& currentNodeInfo = preload.MeshNodeInfos[i];

        const aiMesh* currentAiMesh = scene->mMeshes[currentNodeInfo.MeshIndex];

        // 填充 SubMesh 信息
        Pitaya::Graphic::SubMesh currentSubMesh;
        currentSubMesh.IndexCount = currentSubPreload.IndexCount;
        currentSubMesh.BaseIndex = globalIndexOffset;
        currentSubMesh.BaseVertex = globalVertexOffset;
        currentSubMesh.MaterialIndex = currentAiMesh->mMaterialIndex;
        // 先重置当前 SubMesh 包围盒
        currentSubMesh.BoundingBox.Min = glm::vec3(FLT_MAX);
        currentSubMesh.BoundingBox.Max = glm::vec3(-FLT_MAX);

        // 准备变换矩阵 (将 Mesh 变换烘焙进顶点)
        const glm::mat4& meshGlobalTransform = currentNodeInfo.GlobalTransform;
        glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(meshGlobalTransform)));

        // 填充基础几何数据
        for (uint32_t v = 0; v < currentSubPreload.VertexCount; v++)
        {
            SkinnedMeshVertex& vert = vertexBufferPtr[globalVertexOffset + v];

            // Position
            const aiVector3D& aiPos = currentAiMesh->mVertices[v];
            glm::vec4 localPos(aiPos.x, aiPos.y, aiPos.z, 1.0f);
            vert.Position = glm::vec3(meshGlobalTransform * localPos);

            // 更新包围盒 (SubMesh & Total)
            currentSubMesh.BoundingBox.Min = glm::min(currentSubMesh.BoundingBox.Min, vert.Position);
            currentSubMesh.BoundingBox.Max = glm::max(currentSubMesh.BoundingBox.Max, vert.Position);
            out.BoundingBox.Min = glm::min(out.BoundingBox.Min, vert.Position);
            out.BoundingBox.Max = glm::max(out.BoundingBox.Max, vert.Position);

            // Normal
            if (currentAiMesh->HasNormals())
            {
                const aiVector3D& aiNorm = currentAiMesh->mNormals[v];
                vert.Normal = glm::normalize(normalMatrix * glm::vec3(aiNorm.x, aiNorm.y, aiNorm.z));
            }
            else
            {
                vert.Normal = glm::vec3(0, 1, 0);
            }

            // UV
            if (currentAiMesh->HasTextureCoords(0))
            {
                vert.UV = glm::vec2(currentAiMesh->mTextureCoords[0][v].x, currentAiMesh->mTextureCoords[0][v].y);
            }
            else
            {
                vert.UV = glm::vec2(0, 0);
            }

            // Tangent
            if (currentAiMesh->HasTangentsAndBitangents() && currentAiMesh->HasNormals())
            {
                glm::vec3 T = glm::normalize(normalMatrix * glm::vec3(currentAiMesh->mTangents[v].x, currentAiMesh->mTangents[v].y, currentAiMesh->mTangents[v].z));
                glm::vec3 B = glm::normalize(normalMatrix * glm::vec3(currentAiMesh->mBitangents[v].x, currentAiMesh->mBitangents[v].y, currentAiMesh->mBitangents[v].z));
                glm::vec3 N = glm::normalize(normalMatrix * glm::vec3(currentAiMesh->mNormals[v].x, currentAiMesh->mNormals[v].y, currentAiMesh->mNormals[v].z));

                float handedness = (glm::dot(glm::cross(N, T), B) < 0.0f) ? -1.0f : 1.0f;
                vert.Tangent = glm::vec4(T, handedness);
            }
            else
            {
                vert.Tangent = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
            }

            // 初始化权重 index 为 0
            vert.BoneWeights = glm::vec4(0.0f);
            vert.BoneIndices = glm::vec4(0.0f);
        }

        // 填充骨骼权重 (Weights & Indices)
        for (uint32_t b = 0; b < currentAiMesh->mNumBones; b++)
        {
            const aiBone* currentBone = currentAiMesh->mBones[b];
            const eastl::string_view boneName(currentBone->mName.C_Str(), currentBone->mName.length);

            // 注册/查找骨骼 ID
            const auto [bone, inserted] = boneNameToIdMap.try_emplace(boneName, static_cast<uint32_t>(out.BoneInverseMatrices.size()));
            const uint32_t boneId = bone->second;
            if (inserted)
            {
                // 转换 Offset Matrix (Assimp 格式 -> GLM)
                const aiMatrix4x4& aiOffset = currentBone->mOffsetMatrix;
                glm::mat4 offsetMat;
                offsetMat[0][0] = aiOffset.a1; offsetMat[0][1] = aiOffset.b1; offsetMat[0][2] = aiOffset.c1; offsetMat[0][3] = aiOffset.d1;
                offsetMat[1][0] = aiOffset.a2; offsetMat[1][1] = aiOffset.b2; offsetMat[1][2] = aiOffset.c2; offsetMat[1][3] = aiOffset.d2;
                offsetMat[2][0] = aiOffset.a3; offsetMat[2][1] = aiOffset.b3; offsetMat[2][2] = aiOffset.c3; offsetMat[2][3] = aiOffset.d3;
                offsetMat[3][0] = aiOffset.a4; offsetMat[3][1] = aiOffset.b4; offsetMat[3][2] = aiOffset.c4; offsetMat[3][3] = aiOffset.d4;

                // Assimp 矩阵是 Row-Major，GLM 是 Column-Major，通常 ReadFile 时已经是 Row-Major 内存布局，
                // 但 aiMatrix4x4 成员通常需要转置才能直接对应 glm::mat4 的内存构造。
                // 上面的逐个赋值实际上是在做转置操作 (aiOffset.a1 是 Row1Col1)。
                // 如果需要严格转置，请使用 glm::transpose。上面赋值是按行赋给GLM(列主序)，所以结果是转置后的。
                // 修正：aiMatrix4x4 访问成员就是 Row 1 Col 1。
                // GLM [col][row]。
                // 如果我们写 mat[0][0] = a1 ... 这是把行数据直接填入，等同于没有转置。
                // 此时 mat * vec 行为正确。
                out.BoneInverseMatrices.push_back(glm::transpose(offsetMat));
            }

            // 填充受影响的顶点
            for (uint32_t w = 0; w < currentBone->mNumWeights; w++)
            {
                const aiVertexWeight& aiWeight = currentBone->mWeights[w];
                uint32_t vertexId = aiWeight.mVertexId;

                // 确保不越界
                if (vertexId >= currentSubPreload.VertexCount) continue;

                SkinnedMeshVertex& vert = vertexBufferPtr[globalVertexOffset + vertexId];

                // 找到第一个空闲的权重槽 (Weight == 0)
                if (vert.BoneWeights.x == 0.0f)
                {
                    vert.BoneWeights.x = aiWeight.mWeight;
                    vert.BoneIndices.x = static_cast<float>(boneId);
                }
                else if (vert.BoneWeights.y == 0.0f)
                {
                    vert.BoneWeights.y = aiWeight.mWeight;
                    vert.BoneIndices.y = static_cast<float>(boneId);
                }
                else if (vert.BoneWeights.z == 0.0f)
                {
                    vert.BoneWeights.z = aiWeight.mWeight;
                    vert.BoneIndices.z = static_cast<float>(boneId);
                }
                else if (vert.BoneWeights.w == 0.0f)
                {
                    vert.BoneWeights.w = aiWeight.mWeight;
                    vert.BoneIndices.w = static_cast<float>(boneId);
                }
                // 如果4个都满了 已经设置aiProcess_LimitBoneWeights 直接忽略多余的
            }
        }

        // 索引填充
        for (uint32_t f = 0; f < currentAiMesh->mNumFaces; f++)
        {
            const aiFace& face = currentAiMesh->mFaces[f];
            if (face.mNumIndices != 3) return false;

            indexBufferPtr[globalIndexOffset + f * 3 + 0] = face.mIndices[0];
            indexBufferPtr[globalIndexOffset + f * 3 + 1] = face.mIndices[1];
            indexBufferPtr[globalIndexOffset + f * 3 + 2] = face.mIndices[2];
        }

        // 权重归一化 确保每个顶点的权重和为 1.0
        for (uint32_t v = 0; v < currentSubPreload.VertexCount; v++)
        {
            SkinnedMeshVertex& vert = vertexBufferPtr[globalVertexOffset + v];
            float total = vert.BoneWeights.x + vert.BoneWeights.y + vert.BoneWeights.z + vert.BoneWeights.w;
            if (total > 0.0001f)
            {
                vert.BoneWeights /= total;
            }
        }

        out.SubMeshs.push_back(std::move(currentSubMesh));

        globalVertexOffset += currentSubPreload.VertexCount;
        globalIndexOffset += currentSubPreload.IndexCount;
    }

    out.BoneCount = static_cast<uint32_t>(out.BoneInverseMatrices.size());
    out.MaterialGUIDs = std::forward<Preload>(preload).MaterialGUIDs;
    out.MaterialSources = std::forward<Preload>(preload).MaterialSources;
    out.IsValid = true;
    return true;
}
void Pitaya::Import::AssimpMeshImporter::TraverseNodes(aiNode* node, const glm::mat4& parentTransform, eastl::vector<Pitaya::Import::MeshPreloadResult::MeshNodeInfo>& outMeshInfos)
{
    aiMatrix4x4 aiLocalTransform = node->mTransformation;
    glm::mat4 localTransform = glm::mat4(1.0f);
    localTransform[0][0] = aiLocalTransform.a1;
    localTransform[0][1] = aiLocalTransform.b1;
    localTransform[0][2] = aiLocalTransform.c1;
    localTransform[0][3] = aiLocalTransform.d1;
    localTransform[1][0] = aiLocalTransform.a2;
    localTransform[1][1] = aiLocalTransform.b2;
    localTransform[1][2] = aiLocalTransform.c2;
    localTransform[1][3] = aiLocalTransform.d2;
    localTransform[2][0] = aiLocalTransform.a3;
    localTransform[2][1] = aiLocalTransform.b3;
    localTransform[2][2] = aiLocalTransform.c3;
    localTransform[2][3] = aiLocalTransform.d3;
    localTransform[3][0] = aiLocalTransform.a4;
    localTransform[3][1] = aiLocalTransform.b4;
    localTransform[3][2] = aiLocalTransform.c4;
    localTransform[3][3] = aiLocalTransform.d4;

    glm::mat4 globalTransform = parentTransform * localTransform;
    for (uint32_t i = 0; i < node->mNumMeshes; i++)
    {
        Pitaya::Import::MeshPreloadResult::MeshNodeInfo currentInfo;
        currentInfo.MeshIndex = node->mMeshes[i];
        currentInfo.GlobalTransform = globalTransform;
        outMeshInfos.push_back(currentInfo);
    }

    for (uint32_t i = 0; i < node->mNumChildren; i++)
    {
        TraverseNodes(node->mChildren[i], globalTransform, outMeshInfos);
    }
}
