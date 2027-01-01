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

    // Match the shader's vertex input locations from position at 0 to tangent at 3.
    out.VertexLayout = {
        { Pitaya::Graphic::ShaderVariableType::Float3, 0 },     // Position
        { Pitaya::Graphic::ShaderVariableType::Float3, 1 },     // Normal
        { Pitaya::Graphic::ShaderVariableType::Float2, 2 },     // UV
        { Pitaya::Graphic::ShaderVariableType::Float4, 3 }};    // Tangent

    // Initialize the bounds to an empty box.
    out.BoundingBox.Min = glm::vec3(FLT_MAX);
    out.BoundingBox.Max = glm::vec3(-FLT_MAX);

    // Each StaticMeshVertex occupies 12 floats.
    const uint32_t strideFloats = sizeof(StaticMeshVertex) / sizeof(float);

    out.Vertices.resize(preload.TotalVertexCount * strideFloats);
    out.Indices.resize(preload.TotalIndexCount);

    // Use typed pointers to write directly into the output buffers.
    StaticMeshVertex* vertexBufferPtr = reinterpret_cast<StaticMeshVertex*>(out.Vertices.data());
    uint32_t* indexBufferPtr = out.Indices.data();

    // Pack the submeshes into shared vertex and index buffers.
    uint32_t globalVertexOffset = 0;
    uint32_t globalIndexOffset = 0;
    for (uint32_t i = 0; i < preload.SubMeshCount; i++)
    {
        const auto& currentSubPreload = preload.SubMeshPreloadResults[i];
        const auto& currentNodeInfo = preload.MeshNodeInfos[i];

        // MatchesPreload has already checked this mesh index.
        const aiMesh* currentAiMesh = scene->mMeshes[currentNodeInfo.MeshIndex];

        // Record the submesh offsets, material and bounds.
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
            // Write directly to this vertex's slot in the shared buffer.
            StaticMeshVertex& vert = vertexBufferPtr[globalVertexOffset + v];

            // Position
            const aiVector3D& aiPos = currentAiMesh->mVertices[v];
            glm::vec4 localPos(aiPos.x, aiPos.y, aiPos.z, 1.0f);
            vert.Position = glm::vec3(meshGlobalTransform * localPos);

            // Expand the mesh bounds to include this vertex.
            out.BoundingBox.Min = glm::min(out.BoundingBox.Min, vert.Position);
            out.BoundingBox.Max = glm::max(out.BoundingBox.Max, vert.Position);

            // Use an upward normal when the mesh has no normals.
            if (currentAiMesh->HasNormals())
            {
                const aiVector3D& aiNorm = currentAiMesh->mNormals[v];
                // Transform the normal and restore unit length.
                vert.Normal = glm::normalize(normalMatrix * glm::vec3(aiNorm.x, aiNorm.y, aiNorm.z));
            }
            else
            {
                vert.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
            }

            // Use the first UV channel or zero if none is available.
            if (currentAiMesh->HasTextureCoords(0))
            {
                vert.UV = glm::vec2(currentAiMesh->mTextureCoords[0][v].x, currentAiMesh->mTextureCoords[0][v].y);
            }
            else
            {
                vert.UV = glm::vec2(0.0f, 0.0f);
            }

            // Default to a zero tangent with positive handedness.
            if (currentAiMesh->HasTangentsAndBitangents() && currentAiMesh->HasNormals())
            {
                const aiVector3D& aiTan = currentAiMesh->mTangents[v];
                const aiVector3D& aiBiTan = currentAiMesh->mBitangents[v];
                const aiVector3D& aiNorm = currentAiMesh->mNormals[v]; // Use the source normal to determine handedness.

                // Transform the tangent frame into world space.
                glm::vec3 T = glm::normalize(normalMatrix * glm::vec3(aiTan.x, aiTan.y, aiTan.z));
                glm::vec3 B = glm::normalize(normalMatrix * glm::vec3(aiBiTan.x, aiBiTan.y, aiBiTan.z));
                glm::vec3 N = glm::normalize(normalMatrix * glm::vec3(aiNorm.x, aiNorm.y, aiNorm.z)); // Use the same coordinate space for N, T and B.

                // Store the handedness of the tangent frame in the W component.
                // A negative determinant indicates a flipped frame, as with mirrored UVs.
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

    // Use the fixed vertex layout for skinned meshes.
    out.GUID = guid;
    out.VertexLayout = {
        { Pitaya::Graphic::ShaderVariableType::Float3, 0 },         // Position
        { Pitaya::Graphic::ShaderVariableType::Float3, 1 },         // Normal
        { Pitaya::Graphic::ShaderVariableType::Float2, 2 },         // UV
        { Pitaya::Graphic::ShaderVariableType::Float4, 3 },         // Tangent
        { Pitaya::Graphic::ShaderVariableType::Float4, 4, true },   // Weights (Normalized)
        { Pitaya::Graphic::ShaderVariableType::Float4, 5 }};          // Bone indices stored as floats
        // Bone indices share the float vertex buffer with the other attributes.
        // Read them as Float4 and convert them to integers in the shader.

    // Initialize the bounds to an empty box.
    out.BoundingBox.Min = glm::vec3(FLT_MAX);
    out.BoundingBox.Max = glm::vec3(-FLT_MAX);

    // Each SkinnedMeshVertex occupies 20 floats.
    const uint32_t strideFloats = sizeof(SkinnedMeshVertex) / sizeof(float);
    out.Vertices.resize(preload.TotalVertexCount * strideFloats);
    out.Indices.resize(preload.TotalIndexCount);

    out.SubMeshs.reserve(preload.SubMeshCount);
    out.BoneInverseMatrices.reserve(100); // Reserve space for the estimated bone count.

    // Use typed pointers to write directly into the output buffers.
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

        // Record the submesh offsets, index count and material.
        Pitaya::Graphic::SubMesh currentSubMesh;
        currentSubMesh.IndexCount = currentSubPreload.IndexCount;
        currentSubMesh.BaseIndex = globalIndexOffset;
        currentSubMesh.BaseVertex = globalVertexOffset;
        currentSubMesh.MaterialIndex = currentAiMesh->mMaterialIndex;
        // Start each submesh with empty bounds.
        currentSubMesh.BoundingBox.Min = glm::vec3(FLT_MAX);
        currentSubMesh.BoundingBox.Max = glm::vec3(-FLT_MAX);

        // Prepare to bake the node transform into the vertex data.
        const glm::mat4& meshGlobalTransform = currentNodeInfo.GlobalTransform;
        glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(meshGlobalTransform)));

        // Write the vertex attributes before assigning bone influences.
        for (uint32_t v = 0; v < currentSubPreload.VertexCount; v++)
        {
            SkinnedMeshVertex& vert = vertexBufferPtr[globalVertexOffset + v];

            // Position
            const aiVector3D& aiPos = currentAiMesh->mVertices[v];
            glm::vec4 localPos(aiPos.x, aiPos.y, aiPos.z, 1.0f);
            vert.Position = glm::vec3(meshGlobalTransform * localPos);

            // Expand both the submesh bounds and the overall mesh bounds.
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

            // Clear all bone weights and indices.
            vert.BoneWeights = glm::vec4(0.0f);
            vert.BoneIndices = glm::vec4(0.0f);
        }

        // Assign bone weights and indices to the vertices.
        for (uint32_t b = 0; b < currentAiMesh->mNumBones; b++)
        {
            const aiBone* currentBone = currentAiMesh->mBones[b];
            const eastl::string_view boneName(currentBone->mName.C_Str(), currentBone->mName.length);

            // Reuse the existing bone ID or assign one on first encounter.
            const auto [bone, inserted] = boneNameToIdMap.try_emplace(boneName, static_cast<uint32_t>(out.BoneInverseMatrices.size()));
            const uint32_t boneId = bone->second;
            if (inserted)
            {
                // Convert the Assimp offset matrix to a GLM matrix.
                const aiMatrix4x4& aiOffset = currentBone->mOffsetMatrix;
                glm::mat4 offsetMat;
                offsetMat[0][0] = aiOffset.a1; offsetMat[0][1] = aiOffset.b1; offsetMat[0][2] = aiOffset.c1; offsetMat[0][3] = aiOffset.d1;
                offsetMat[1][0] = aiOffset.a2; offsetMat[1][1] = aiOffset.b2; offsetMat[1][2] = aiOffset.c2; offsetMat[1][3] = aiOffset.d2;
                offsetMat[2][0] = aiOffset.a3; offsetMat[2][1] = aiOffset.b3; offsetMat[2][2] = aiOffset.c3; offsetMat[2][3] = aiOffset.d3;
                offsetMat[3][0] = aiOffset.a4; offsetMat[3][1] = aiOffset.b4; offsetMat[3][2] = aiOffset.c4; offsetMat[3][3] = aiOffset.d4;

                // Assimp stores matrices by row. GLM indexes elements by [column][row].
                // The assignments above preserve each element's row and column.
                // For example, the first column maps as follows.
                //     aiOffset.a1 -> offsetMat[0][0]
                //     aiOffset.b1 -> offsetMat[0][1]
                //     aiOffset.c1 -> offsetMat[0][2]
                //     aiOffset.d1 -> offsetMat[0][3]
                // The explicit transpose below turns this column into the first stored row.
                out.BoneInverseMatrices.push_back(glm::transpose(offsetMat));
            }

            // Apply this bone's weights to the vertices it influences.
            for (uint32_t w = 0; w < currentBone->mNumWeights; w++)
            {
                const aiVertexWeight& aiWeight = currentBone->mWeights[w];
                uint32_t vertexId = aiWeight.mVertexId;

                // Skip vertex IDs outside the current submesh.
                if (vertexId >= currentSubPreload.VertexCount) continue;

                SkinnedMeshVertex& vert = vertexBufferPtr[globalVertexOffset + vertexId];

                // Use the first slot with a zero weight.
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
                // Ignore any excess influences after aiProcess_LimitBoneWeights.
            }
        }

        // Write the triangle indices.
        for (uint32_t f = 0; f < currentAiMesh->mNumFaces; f++)
        {
            const aiFace& face = currentAiMesh->mFaces[f];
            if (face.mNumIndices != 3) return false;

            indexBufferPtr[globalIndexOffset + f * 3 + 0] = face.mIndices[0];
            indexBufferPtr[globalIndexOffset + f * 3 + 1] = face.mIndices[1];
            indexBufferPtr[globalIndexOffset + f * 3 + 2] = face.mIndices[2];
        }

        // Normalize nonzero weights so each vertex's weights sum to one.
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
