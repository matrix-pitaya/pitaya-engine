#include<Asset/AssetHub.h>
#include<Application/Built-in.h>
#include<Core/Utils/Path.h>
#include<Core/Utils/String.h>
#include<Core/Utils/System.h>
#include<Core/Utils/Time.h>
#include<Graphic/Common/TextureCubemapFace.h>
#include<Graphic/Frontend/Shader/Shader.h>
#include<Import/Import.h>
#include<Import/Common/ShaderDescriptor.h>
#include<Import/ShaderImporter/ShaderImporter.h>
#include<Import/Common/MeshVertex.h>
#include<Log/Common/FuncTable.h>
#include<Task/Common/FuncTable.h>

#include<thirdparty/ASSIMP/include/rapidjson/document.h>

#include<charconv>
#include<chrono>
#include<cmath>
#include<cstring>
#include<exception>

uint64_t Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::Compute(const std::filesystem::path& path, eastl::vector<std::filesystem::path>* dependencies)
{
    if (dependencies) { dependencies->clear(); }
    SourceFingerprint fingerprint;
    if (!fingerprint.AddFile(path)) { return 0; }

    bool valid = true;
    const auto key = Key(path);
    if (!VisitDependencies(path, [&](const std::filesystem::path& file)
    {
        if (Key(file) == key) { return true; }
        if (dependencies)
            dependencies->emplace_back(file.lexically_normal());

        valid = valid && fingerprint.AddFile(file);
        // Keep recording missing dependencies so reimport can repair them.
        return valid || dependencies;
    }))
        return 0;

    return valid ? fingerprint.value : 0;
}
uint64_t Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::ComputeShader(const std::string& descriptor, std::span<const std::filesystem::path> stages)
{
    // Hash the exact descriptor snapshot used to select the stages and generate the material layout.
    SourceFingerprint fingerprint;
    const uint64_t length = descriptor.size();
    fingerprint.AddBytes(&length, sizeof(length));
    fingerprint.AddBytes(descriptor.data(), descriptor.size());
    for (const auto& stage : stages)
        if (!fingerprint.AddFile(stage)) { return 0; }

    return fingerprint.value;
}
bool Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::Affects(const std::filesystem::path& source, const std::filesystem::path& changed)
{
    if (source.empty() || changed.empty()) { return false; }
    const auto target = Key(changed);
    if (target.empty()) { return false; }
    const auto key = Key(source);
    if (key == target) { return true; }

    const auto extension = Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(source.extension()));
    if (IsShader(extension) || extension == ".cubemap")
        return key.parent_path() == target.parent_path() && Slot(changed, extension == ".cubemap") >= 0;

    bool matches = false;
    VisitDependencies(source, [&](const std::filesystem::path& file)
    {
        matches = Key(file) == target;
        return !matches;
    });
    return matches;
}
std::filesystem::path Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::Key(const std::filesystem::path& path)
{
    if (path.empty()) { return {}; }
    if (Pitaya::IO::IsVirtualPath(path))
        return Pitaya::Core::PathKey(Pitaya::IO::ResolvePath(path));
    std::error_code error;
    const auto absolute = path.is_absolute() ? path : std::filesystem::absolute(path, error);
    return error ? std::filesystem::path{} : Pitaya::Core::PathKey(absolute);
}
bool Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::IsShader(eastl::string_view extension)
{
    return extension == ".shader" || extension == ".vert" || extension == ".frag" || extension == ".geom";
}
int Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::Slot(const std::filesystem::path& file, bool cube)
{
    if (!cube)
    {
        const auto extension = Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(file.extension()));
        return extension == ".vert" ? 0 : extension == ".frag" ? 1 : extension == ".geom" ? 2 : -1;
    }
    if (!AssetLoader::IsTexture2D(file)) { return -1; }
    const auto stem = Pitaya::Core::ToUTF8(file.stem());
    const auto face = Pitaya::Graphic::ToEnum<Pitaya::Graphic::TextureCubemapFace>(Pitaya::Core::ToStringView(stem));
    return face == Pitaya::Graphic::TextureCubemapFace::Unknown ? -1 : static_cast<int>(face);
}
template<typename Visitor>
bool Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::VisitFolder(const std::filesystem::path& source, bool cube, Visitor&& visit)
{
    // Use import order, independent of the directory iterator's enumeration order.
    std::filesystem::path files[6];
    const bool valid = AssetLoader::ScanFolder(source, [&](const std::filesystem::path& file)
    {
        const int index = Slot(file, cube);
        if (index < 0) { return true; }
        if (!files[index].empty()) { return false; }
        files[index] = file;
        return true;
    });
    if (!valid) { return false; }
    const int count = cube ? 6 : (files[2].empty() ? 2 : 3);
    for (int i = 0; i < count; ++i)
    {
        if (files[i].empty()) { return false; }
        if (!visit(files[i])) { return false; }
    }
    return true;
}
template<typename Visitor>
bool Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::VisitDependencies(const std::filesystem::path& source, Visitor&& visit)
{
    if (AssetLoader::IsTexture2D(source))
        return visit(AssetRegistry::MetadataPath(source));

    const auto extension = Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(source.extension()));
    if (extension == ".cubemap")
        return VisitFolder(source, true, visit);

    if (extension != ".obj" && extension != ".gltf" && extension != ".glb") { return true; }
    std::ifstream file;
    if (Pitaya::IO::OpenRead(source, file) != Pitaya::IO::FileResult::Success) { return false; }
    const auto relative = [&](std::string_view name)
    {
        if (name.empty() || name.find(':') != std::string_view::npos ||
            name.find('\0') != std::string_view::npos)
            return false;

        std::filesystem::path path;
        try
        {
            path = std::u8string(name.begin(), name.end());
        }
        catch (const std::system_error&)
        {
            // A malformed UTF-8 path cannot be represented on this host.
            return false;
        }
        if (path.has_root_path())
            return false;
        const auto dependency = Pitaya::IO::ResolveDependency(source, path);
        if (dependency.empty())
            return false;
        if (!Pitaya::IO::IsVirtualPath(dependency))
            return visit(source.parent_path() / path);

        const auto file = Pitaya::IO::ResolvePath(dependency);
        return !file.empty() && visit(file);
    };
    if (extension == ".obj")
        return VisitMaterialLibraries(file, relative);
    return VisitBuffers(source, file, extension == ".glb", relative);
}
template<typename Visitor>
bool Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::VisitMaterialLibraries(std::ifstream& file, Visitor&& visit)
{
    std::string line;
    while (std::getline(file, line))
    {
        std::string_view text(line);
        const auto begin = text.find_first_not_of(" \t");
        if (begin == text.npos) { continue; }
        text.remove_prefix(begin);
        if (!text.starts_with("mtllib ") && !text.starts_with("mtllib\t")) { continue; }
        text.remove_prefix(6);
        text = text.substr(0, text.find('#'));
        const auto first = text.find_first_not_of(" \t\r");
        if (first == text.npos) { return false; }
        const auto last = text.find_last_not_of(" \t\r");
        if (!visit(text.substr(first, last - first + 1))) { return false; }
    }
    return file.eof() && !file.bad();
}
template<typename Visitor>
bool Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::VisitBuffers(const std::filesystem::path& source, std::ifstream& file, bool binary, Visitor&& visit)
{
    // GLB v2 starts with a 12-byte header and the JSON chunk header.
    uintmax_t size = 0;
    if (Pitaya::IO::GetFileSize(source, size) != Pitaya::IO::FileResult::Success) { return false; }
    if (binary)
    {
        uint32_t header[5];
        if (!file.read(reinterpret_cast<char*>(header), sizeof(header)) || header[0] != 0x46546C67 ||
            header[1] != 2 || header[2] != size || header[4] != 0x4E4F534A || header[3] > size - sizeof(header))
            return false;
        size = header[3];
    }
    if (!size || size > 64 * 1024 * 1024) { return false; }
    std::string json(size, '\0');
    if (!file.read(json.data(), size)) { return false; }
    rapidjson::Document document;
    document.ParseInsitu<rapidjson::kParseIterativeFlag | rapidjson::kParseValidateEncodingFlag>(json.data());
    if (document.HasParseError() || !document.IsObject()) { return false; }
    const auto buffers = document.FindMember("buffers");
    if (buffers == document.MemberEnd()) { return true; }
    if (!buffers->value.IsArray()) { return false; }
    for (const auto& buffer : buffers->value.GetArray())
    {
        if (!buffer.IsObject()) { return false; }
        const auto uri = buffer.FindMember("uri");
        if (uri == buffer.MemberEnd()) { continue; }
        if (!uri->value.IsString()) { return false; }
        std::string_view name(uri->value.GetString(), uri->value.GetStringLength());
        if (name.starts_with("data:")) { continue; }
        std::string decoded;
        for (size_t i = 0; i < name.size(); ++i)
        {
            if (name[i] != '%')
            {
                decoded += name[i];
                continue;
            }
            if (i + 2 >= name.size()) { return false; }
            unsigned int byte;
            const auto* end = name.data() + i + 3;
            if (std::from_chars(end - 2, end, byte, 16).ptr != end) { return false; }
            decoded += static_cast<char>(byte);
            i += 2;
        }
        if (!visit(decoded)) { return false; }
    }
    return true;
}
void Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::AddBytes(const void* data, size_t size)
{
    const auto* bytes = static_cast<const unsigned char*>(data);
    for (size_t i = 0; i < size; ++i)
        value = (value ^ bytes[i]) * 1099511628211ull;
}
bool Pitaya::Asset::AssetHub::AssetLoader::SourceFingerprint::AddFile(const std::filesystem::path& path)
{
    uintmax_t size = 0;
    if (Pitaya::IO::GetFileSize(path, size) != Pitaya::IO::FileResult::Success)
        return false;
    std::ifstream file;
    if (Pitaya::IO::OpenRead(path, file) != Pitaya::IO::FileResult::Success) { return false; }
    const auto name = path.filename().generic_u8string();
    AddBytes(name.c_str(), name.size() + 1);
    AddBytes(&size, sizeof(size));
    char block[65536];
    uint64_t total = 0;
    while (file.read(block, sizeof(block)) || file.gcount())
    {
        AddBytes(block, file.gcount());
        total += file.gcount();
    }
    return file.eof() && !file.bad() && total == size;
}

template<bool Reading>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Transfer(auto& command)
{
    uint32_t magic = Magic;
    uint32_t version = Version;
    auto id = command.Id.GetWords();
    if (!Fields(magic, version, id) || magic != Magic || version != Version || id != command.Id.GetWords())
        return false;

    // Stable tags are independent of std::variant ordering.
    uint8_t tag = 0;
    if constexpr (Reading)
        if (!Fields(tag)) { return false; }

    return Entry<Pitaya::Import::Texture2DImportResult>(command, tag, 1, Pitaya::Render::ResourceType::Texture) ||
        Entry<Pitaya::Import::TextureCubemapImportResult>(command, tag, 2, Pitaya::Render::ResourceType::Texture) ||
        Entry<Pitaya::Import::ShaderImportResult>(command, tag, 3, Pitaya::Render::ResourceType::Shader) ||
        Entry<Pitaya::Import::StaticMeshImportResult>(command, tag, 4, Pitaya::Render::ResourceType::Mesh) ||
        Entry<Pitaya::Import::SkinnedMeshImportResult>(command, tag, 5, Pitaya::Render::ResourceType::Mesh) ||
        Entry<Pitaya::Import::SkyBoxImportResult>(command, tag, 6, Pitaya::Render::ResourceType::SkyBox);
}
template<bool Reading>
template<typename T>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Entry(auto& command, uint8_t tag, uint8_t expected, Pitaya::Render::ResourceType type)
{
    if constexpr (Reading)
    {
        if (tag != expected || (command.Type != Pitaya::Render::ResourceType::Invalid && command.Type != type))
            return false;

        command.Type = type;
        auto& data = command.Data.template emplace<T>();
        data.GUID = command.Id;
        return Payload<T>(data);
    }
    else
    {
        const auto* data = std::get_if<T>(&command.Data);
        return data && command.Type == type && Fields(expected) && Payload<T>(*data);
    }
}
template<bool Reading>
template<typename T>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Block(T* data, size_t count)
{
    static_assert(std::is_trivially_copyable_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool>);
    if (!count) { return true; }
    if (count > Remaining / sizeof(T)) { return false; }

    size_t bytes = count * sizeof(T);
    Remaining -= bytes;
    if constexpr (Reading)
    {
        if (!File.read(reinterpret_cast<char*>(data), bytes)) { return false; }
    }
    else if (!File.Write(data, bytes))
    {
        return false;
    }

    // Detect corruption during the same streaming pass, without a second payload buffer.
    const auto* ptr = reinterpret_cast<const uint8_t*>(data);
    while (bytes >= sizeof(uint64_t))
    {
        uint64_t word;
        std::memcpy(&word, ptr, sizeof(word));
        Checksum = (Checksum ^ word) * 1099511628211ull;
        ptr += sizeof(word);
        bytes -= sizeof(word);
    }
    for (size_t i = 0; i < bytes; ++i)
        Checksum = (Checksum ^ ptr[i]) * 1099511628211ull;

    return true;
}
template<bool Reading>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Fields(auto&... fields)
{
    return (Block(&fields, 1) && ...);
}
template<bool Reading>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Resize(auto& values, size_t limit, size_t itemBytes)
{
    if (values.size() > limit) { return false; }
    auto count = static_cast<uint32_t>(values.size());
    if (!Fields(count) || count > limit || count > Remaining / itemBytes)
        return false;

    if constexpr (Reading)
        values.resize(count);
    return true;
}
template<bool Reading>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Array(auto& values, size_t limit)
{
    return Resize(values, limit, sizeof(*values.data())) && Block(values.data(), values.size());
}
template<bool Reading>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Identifiers(auto& ids, size_t limit)
{
    if (!Resize(ids, limit, sizeof(ids.front().GetWords())))
        return false;

    for (auto& id : ids)
    {
        auto words = id.GetWords();
        if (!Fields(words))
            return false;

        if constexpr (Reading)
            id = Pitaya::Core::GUID(words);
    }
    return true;
}
template<bool Reading>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Pixels(auto& values, int width, int height, size_t bytesPerPixel)
{
    if (width <= 0 || height <= 0 || static_cast<uint64_t>(width) * height > Remaining / bytesPerPixel)
        return false;

    const size_t count = static_cast<size_t>(width) * height * bytesPerPixel / sizeof(*values.data());
    if constexpr (Reading)
        values.resize(count);
    return count == values.size() && Block(values.data(), count);
}
template<bool Reading>
template<typename T>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Payload(auto& data)
{
    if constexpr (std::is_same_v<T, Pitaya::Import::Texture2DImportResult> || std::is_same_v<T, Pitaya::Import::TextureCubemapImportResult>)
    {
        uint8_t flags = (data.IsGenerateMipmap ? 1 : 0) | (data.isNearest ? 2 : 0);
        if (!Fields(data.Usage, flags, data.Width, data.Height, data.Channels) ||
            data.Usage >= TextureUsage::Invalid || flags > 3)
            return false;

        if constexpr (Reading)
        {
            data.IsGenerateMipmap = (flags & 1) != 0;
            data.isNearest = (flags & 2) != 0;
        }

        const size_t stride = data.Usage == TextureUsage::HDR ? 4 * sizeof(float) : 4;
        if constexpr (std::is_same_v<T, Pitaya::Import::Texture2DImportResult>)
        {
            return Fields(data.AddressMode) && data.AddressMode <= Pitaya::Graphic::Texture2D::AddressMode::ClampToEdge &&
                data.Channels == 4 && Pixels(data.Data, data.Width, data.Height, stride);
        }
        else
        {
            for (size_t i = 0; i < data.Data.size(); ++i)
                if (data.Width[i] != data.Width[0] || data.Height[i] != data.Width[0] || data.Channels[i] != 4 ||
                    !Pixels(data.Data[i], data.Width[i], data.Height[i], stride))
                    return false;
            return true;
        }
    }
    else if constexpr (std::is_same_v<T, Pitaya::Import::SkyBoxImportResult>)
    {
        return Fields(data.Width, data.Height) && Pixels(data.Data, data.Width, data.Height, 4 * sizeof(float));
    }
    else if constexpr (std::is_same_v<T, Pitaya::Import::ShaderImportResult>)
    {
        auto type = data.Type.GetEnum();
        constexpr size_t maxSource = 16 * 1024 * 1024;
        if (!Fields(type) || (type != Pitaya::Graphic::Shader::VF && type != Pitaya::Graphic::Shader::VFG) ||
            !Array(data.VertexSource, maxSource) || !Array(data.FragmentSource, maxSource) ||
            !Array(data.GeometrySource, maxSource))
            return false;

        if constexpr (Reading)
            data.Type = type;
        return !data.VertexSource.empty() && !data.FragmentSource.empty() &&
            (type == Pitaya::Graphic::Shader::VFG) == !data.GeometrySource.empty();
    }
    else
    {
        return Mesh(data);
    }
}
template<bool Reading>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Layout(auto& layout)
{
    const auto& elements = layout.GetElements();
    if (elements.size() > 32) { return false; }
    auto count = static_cast<uint32_t>(elements.size());
    if (!Fields(count) || !count || count > 32)
        return false;

    eastl::vector<Pitaya::Graphic::BufferElement> decoded;
    uint32_t used = 0;
    for (uint32_t i = 0; i < count; ++i)
    {
        Pitaya::Graphic::BufferElement element;
        if constexpr (!Reading)
            element = elements[i];
        uint8_t flags = (element.Normalized ? 1 : 0) | (element.Instanced ? 2 : 0);
        if (!Fields(element.Type, element.Location, flags) || element.Type >= Pitaya::Graphic::ShaderVariableType::Invalid ||
            element.Location >= 32 || flags > 3 || (used & (1u << element.Location)))
            return false;

        used |= 1u << element.Location;
        if constexpr (Reading)
            decoded.emplace_back(element.Type, element.Location, (flags & 1) != 0, (flags & 2) != 0);
    }
    if constexpr (Reading)
        layout = Pitaya::Graphic::BufferLayout(decoded);
    return layout.GetStride() != 0;
}
template<bool Reading>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Materials(auto& materials)
{
    // Even an unnamed material with six empty texture paths has seven length prefixes.
    constexpr size_t minBytes = 7 * sizeof(uint32_t) + 2 * sizeof(glm::vec4) + 2 * sizeof(float);
    if (!Resize(materials, 65536, minBytes))
        return false;

    for (auto& source : materials)
    {
        if (!Array(source.Name, 65536) || !Fields(source.BaseColorFactor, source.EmissiveFactor,
            source.MetallicFactor, source.RoughnessFactor))
            return false;

        for (auto& path : source.Textures)
        {
            std::u8string text;
            if constexpr (!Reading)
                text = path.u8string();
            if (!Array(text, 65536) || text.find(u8'\0') != std::u8string::npos)
                return false;
            if constexpr (Reading)
                path = std::filesystem::path(text);
        }
    }
    return true;
}
template<bool Reading>
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Archive<Reading>::Mesh(auto& data)
{
    if constexpr (!Reading)
        if (!data.IsValid) { return false; }

    if (!Layout(data.VertexLayout) || !Array(data.Vertices) || !Array(data.Indices) || !Array(data.SubMeshs, 1048576) ||
        !Identifiers(data.MaterialGUIDs, 65536) || !Materials(data.MaterialSources) || !Fields(data.BoundingBox) ||
        data.Vertices.empty() || data.Indices.empty() || data.SubMeshs.empty() ||
        data.MaterialSources.size() > data.MaterialGUIDs.size())
        return false;

    const auto stride = data.VertexLayout.GetStride();
    const size_t bytes = data.Vertices.size() * sizeof(float);
    if (bytes % stride != 0) { return false; }
    const size_t vertices = bytes / stride;
    size_t offset = 0;
    for (const auto& sub : data.SubMeshs)
    {
        if (sub.BaseIndex != offset || sub.IndexCount > data.Indices.size() - offset ||
            sub.BaseVertex >= vertices || sub.MaterialIndex >= data.MaterialGUIDs.size())
            return false;

        const size_t end = offset + sub.IndexCount;
        for (; offset < end; ++offset)
            if (data.Indices[offset] >= vertices - sub.BaseVertex) { return false; }
    }
    if (offset != data.Indices.size()) { return false; }

    if constexpr (requires { data.BoneCount; })
    {
        if (!Array(data.BoneInverseMatrices, 65536)) { return false; }
        if constexpr (Reading)
            data.BoneCount = static_cast<uint32_t>(data.BoneInverseMatrices.size());
        if (!data.BoneCount || data.BoneCount != data.BoneInverseMatrices.size())
            return false;
    }
    if constexpr (Reading)
        data.IsValid = true;
    return true;
}

bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Read(const std::filesystem::path& file, Pitaya::Render::ResourceCommand& command)
{
    try
    {
        Archive<true> input;
        if (!command.Id || Pitaya::IO::OpenRead(file, input.File, true) != Pitaya::IO::FileResult::Success)
            return false;
        const std::streamoff size = input.File.tellg();
        if (size < 8 || size > static_cast<std::streamoff>(MaxBytes + sizeof(input.Checksum)))
            return false;

        input.Remaining = static_cast<size_t>(size) - sizeof(input.Checksum);
        input.File.seekg(0);
        Pitaya::Render::ResourceCommand decoded{ {}, command.Id, command.Revision, command.Type };
        if (!input.Transfer(decoded) || input.Remaining != 0)
            return false;

        uint64_t stored;
        if (!input.File.read(reinterpret_cast<char*>(&stored), sizeof(stored)) || stored != input.Checksum)
            return false;

        command = std::move(decoded);
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}
bool Pitaya::Asset::AssetHub::AssetLoader::ArtifactCodec::Write(const std::filesystem::path& file, const Pitaya::Render::ResourceCommand& command)
{
    try
    {
        Archive<false> output;
        if (!command.Id || Pitaya::IO::OpenWrite(file, output.File) != Pitaya::IO::FileResult::Success || !output.Transfer(command))
            return false;

        return output.File.Write(&output.Checksum, sizeof(output.Checksum)) &&
            output.File.Commit() == Pitaya::IO::FileResult::Success;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

// Import jobs only touch source files and CPU data. The render thread owns GPU handles.
bool Pitaya::Asset::AssetHub::AssetLoader::Load(const std::filesystem::path& path, Pitaya::Render::ResourceCommand& command, LoadResult& result)
{
    if (command.Type == Pitaya::Render::ResourceType::Shader)
        return LoadShader(path, command, result);

    const auto fingerprint = SourceFingerprint::Compute(path, &result.Dependencies);
    const auto file = GetArtifactPath(command.Id, command.Type, fingerprint);
    if (fingerprint && ArtifactCodec::Read(file, command))
        return true;

    if (!Decode(path, command))
        return false;

    // A file edited during import must not poison the previous cache key.
    if (fingerprint && fingerprint == SourceFingerprint::Compute(path))
    {
        if (Pitaya::IO::CreateDirectories(file.parent_path()) == Pitaya::IO::FileResult::Success)
            ArtifactCodec::Write(file, command);
    }
    return true;
}
bool Pitaya::Asset::AssetHub::AssetLoader::IsFolderDependency(const std::filesystem::path& source, const std::filesystem::path& changed)
{
    const auto ext = Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(source.extension()));
    return (ext == ".shader" || ext == ".vert" || ext == ".frag" || ext == ".geom" || ext == ".cubemap") &&
        SourceFingerprint::Affects(source, changed);
}

std::filesystem::path Pitaya::Asset::AssetHub::AssetLoader::GetArtifactPath(const Pitaya::Core::GUID& id, Pitaya::Render::ResourceType type, uint64_t fingerprint)
{
    return Pitaya::IO::GetRoot(Pitaya::IO::Directory::Cache) / id.ToString<std::string_view>() /
        (std::to_string(static_cast<unsigned>(type)) + "-" + std::to_string(fingerprint) + ".bin");
}

bool Pitaya::Asset::AssetHub::AssetLoader::IsTexture2D(const std::filesystem::path& path)
{
    const auto extension = Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(path.extension()));
    return extension == ".png" || extension == ".jpg" || extension == ".jpeg" ||
        extension == ".bmp" || extension == ".tga" || extension == ".gif" || extension == ".hdr";
}
bool Pitaya::Asset::AssetHub::AssetLoader::Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, Pitaya::Import::Texture2DImportResult& out)
{
    Pitaya::Core::GUID id;
    Pitaya::Import::TextureImportSettings settings;
    if (!AssetRegistry::ReadMetadata(AssetRegistry::MetadataPath(path), id, &settings) || id != guid)
        throw std::runtime_error("Invalid texture metadata: " + Pitaya::Core::ToUTF8(path) + ".meta");

    return Pitaya::IO::IsFile(path) && Pitaya::Import::Import(guid, path, true, settings, out);
}
bool Pitaya::Asset::AssetHub::AssetLoader::Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, Pitaya::Import::TextureCubemapImportResult& out)
{
    if (Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(path.extension())) != ".cubemap" || !Pitaya::IO::IsFile(path))
        return false;

    eastl::vector<std::filesystem::path> faces(out.Data.size());
    size_t count = 0;
    const bool valid = ScanFolder(path, [&](const std::filesystem::path& file)
    {
        if (!IsTexture2D(file)) { return true; }
        const auto stem = Pitaya::Core::ToUTF8(file.stem());
        const auto face = Pitaya::Graphic::ToEnum<Pitaya::Graphic::TextureCubemapFace>(Pitaya::Core::ToStringView(stem));
        if (face == Pitaya::Graphic::TextureCubemapFace::Unknown) { return true; }
        auto& slot = faces[static_cast<size_t>(face)];
        if (!slot.empty()) { return false; }
        slot = file;
        ++count;
        return true;
    });
    return valid && count == faces.size() && Pitaya::Import::Import(guid, path, faces, true, true, out);
}
bool Pitaya::Asset::AssetHub::AssetLoader::LoadShader(const std::filesystem::path& path, Pitaya::Render::ResourceCommand& command, LoadResult& result)
{
    const auto extension = Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(path.extension()));
    if ((extension != ".shader" && extension != ".vert" && extension != ".frag" && extension != ".geom") || !Pitaya::IO::IsFile(path))
        return false;

    std::string source;
    Pitaya::Import::ShaderDescriptor descriptor;
    if (extension == ".shader")
    {
        if (Pitaya::IO::ReadText(path, source, 16 * 1024 * 1024) != Pitaya::IO::FileResult::Success ||
            !descriptor.DeserializeFromString(source))
            return false;
    }

    auto& vertex = descriptor.Vertex;
    auto& fragment = descriptor.Fragment;
    auto& geometry = descriptor.Geometry;
    const auto folder = path.parent_path();
    result.NamedStages = !vertex.empty() || !fragment.empty() || !geometry.empty();
    if (result.NamedStages)
    {
        const auto resolve = [&](std::filesystem::path& name, const char* suffix)
        {
            if (name.empty() || name != name.filename() || Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(name.extension())) != suffix)
                return false;

            name = Pitaya::Core::ResolveRelativePath(folder, folder, name);
            return !name.empty() && Pitaya::Core::PathKey(name.parent_path()) == Pitaya::Core::PathKey(folder);
        };
        if (!resolve(vertex, ".vert") || !resolve(fragment, ".frag") || (!geometry.empty() && !resolve(geometry, ".geom")))
            return false;
    }
    else
    {
        // Legacy shaders discover one file per stage in the source directory.
        const bool valid = ScanFolder(path, [&](const std::filesystem::path& file)
        {
            const auto stage = Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(file.extension()));
            auto* slot = stage == ".vert" ? &vertex : stage == ".frag" ? &fragment : stage == ".geom" ? &geometry : nullptr;
            if (!slot) { return true; }
            if (!slot->empty()) { return false; }
            *slot = file;
            return true;
        });
        if (!valid || vertex.empty() || fragment.empty()) { return false; }
    }

    // Record missing stages as well so creating the file can repair a failed import.
    result.Dependencies = { vertex, fragment };
    if (!geometry.empty())
        result.Dependencies.push_back(geometry);

    const std::span<const std::filesystem::path> stages(result.Dependencies.data(), result.Dependencies.size());
    const auto fingerprint = SourceFingerprint::ComputeShader(source, stages);
    if (!fingerprint)
        return false;

    const auto file = GetArtifactPath(command.Id, command.Type, fingerprint);
    if (!ArtifactCodec::Read(file, command))
    {
        auto& data = command.Data.emplace<Pitaya::Import::ShaderImportResult>();
        const bool loaded = geometry.empty()
            ? Pitaya::Import::Import(command.Id, folder, vertex, fragment, data)
            : Pitaya::Import::Import(command.Id, folder, vertex, fragment, geometry, data);
        if (!loaded || fingerprint != SourceFingerprint::ComputeShader(source, stages))
            return false;

        // Artifacts hold unmodified GLSL. Generate accessors and CPU slots together on every load.
        if (Pitaya::IO::CreateDirectories(file.parent_path()) == Pitaya::IO::FileResult::Success)
            ArtifactCodec::Write(file, command);
    }
    return Pitaya::Import::ShaderImporter::ApplyProperties(std::move(descriptor), std::get<Pitaya::Import::ShaderImportResult>(command.Data));
}
bool Pitaya::Asset::AssetHub::AssetLoader::Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, Pitaya::Import::SkyBoxImportResult& out)
{
    return IsTexture2D(path) && Pitaya::IO::IsFile(path) && Pitaya::Import::Import(guid, path, true, out);
}
bool Pitaya::Asset::AssetHub::AssetLoader::Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, Pitaya::Import::StaticMeshImportResult& out)
{
    return LoadTypedMesh(guid, path, out);
}
bool Pitaya::Asset::AssetHub::AssetLoader::Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, Pitaya::Import::SkinnedMeshImportResult& out)
{
    return LoadTypedMesh(guid, path, out);
}
bool Pitaya::Asset::AssetHub::AssetLoader::LoadMesh(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, std::variant<Pitaya::Import::StaticMeshImportResult, Pitaya::Import::SkinnedMeshImportResult>& out)
{
    out = {};
    const auto extension = Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(path.extension()));
    if (extension != ".obj" && extension != ".fbx" && extension != ".gltf" && extension != ".glb" && extension != ".dae")
        return false;

    return Pitaya::IO::IsFile(path) && Pitaya::Import::Import(guid, path, out);
}

template<typename Visitor>
bool Pitaya::Asset::AssetHub::AssetLoader::ScanFolder(const std::filesystem::path& path, Visitor&& visit)
{
    const auto folder = path.has_parent_path() ? path.parent_path() : std::filesystem::path(".");
    return Pitaya::IO::EnumerateDirectory(folder, false, [&](const std::filesystem::directory_entry& entry)
    {
        std::error_code error;
        const bool regular = entry.is_regular_file(error);
        return !error && (!regular || visit(entry.path()));
    }) == Pitaya::IO::FileResult::Success;
}
template<typename T>
bool Pitaya::Asset::AssetHub::AssetLoader::LoadTypedMesh(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, T& out)
{
    out = {};
    std::variant<Pitaya::Import::StaticMeshImportResult, Pitaya::Import::SkinnedMeshImportResult> mesh;
    if (!LoadMesh(guid, path, mesh) || !std::holds_alternative<T>(mesh)) { return false; }
    out = std::move(std::get<T>(mesh));
    return true;
}
template<typename Payload>
bool Pitaya::Asset::AssetHub::AssetLoader::DecodeFile(const std::filesystem::path& path, Pitaya::Render::ResourceCommand& command)
{
    Payload data;
    if (!Load(command.Id, path, data))
        return false;

    command.Data = std::move(data);
    return true;
}
bool Pitaya::Asset::AssetHub::AssetLoader::Decode(const std::filesystem::path& path, Pitaya::Render::ResourceCommand& command)
{
    if (command.Type == Pitaya::Render::ResourceType::Mesh)
    {
        std::variant<Pitaya::Import::StaticMeshImportResult, Pitaya::Import::SkinnedMeshImportResult> mesh;
        if (!LoadMesh(command.Id, path, mesh))
            return false;

        std::visit([&](auto& data) { command.Data = std::move(data); }, mesh);
        return true;
    }
    switch (command.Type)
    {
        case Pitaya::Render::ResourceType::Texture:
            return IsTexture2D(path)
                ? DecodeFile<Pitaya::Import::Texture2DImportResult>(path, command)
                : DecodeFile<Pitaya::Import::TextureCubemapImportResult>(path, command);
        case Pitaya::Render::ResourceType::SkyBox:
            return DecodeFile<Pitaya::Import::SkyBoxImportResult>(path, command);
        default:
            return false;
    }
}

void Pitaya::Asset::AssetHub::AssetSourceIndex::FindDependents(const std::filesystem::path& file,
    eastl::unordered_map<Pitaya::Core::GUID, std::filesystem::path>& affected, const std::filesystem::path& renamed) const
{
    if (file.empty())
        return;

    // Auxiliary files such as .mtl or .bin do not need a GUID of their own.
    const auto key = Pitaya::Core::PathKey(file);
    const auto it = dependents.find(key);
    if (it != dependents.end())
        for (const auto& id : it->second)
            affected.try_emplace(id);

    const auto folder = key.parent_path();
    for (const auto& [id, source] : sources)
    {
        if (source.Path == key && !renamed.empty())
            affected.insert_or_assign(id, renamed);
        // A newly added shader stage or cubemap face is not in the last import yet.
        else if (source.Path == key || (!source.NamedStages && source.Path.native().starts_with(folder.native()) &&
            source.Path.parent_path() == folder && AssetLoader::IsFolderDependency(source.Path, key)))
            affected.try_emplace(id);
    }
}

bool Pitaya::Asset::AssetHub::Initialize()
{
    commands.reserve(64);
    return true;
}
void Pitaya::Asset::AssetHub::Release()
{
    cache.Clear();
}
bool Pitaya::Asset::AssetHub::Startup()
{
    if (!registry.Initialize())
        return false;

    acceptingRequests = true;
    InitializeBuiltIns();
    return true;
}
void Pitaya::Asset::AssetHub::Shutdown() noexcept
{
    acceptingRequests = false;
    requests.Clear();
}
void Pitaya::Asset::AssetHub::ProcessFileChanges(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, std::span<const Pitaya::IO::FileChange> changes)
{
    if (!acceptingRequests || changes.empty())
        return;

    // Collect first. ReloadSource updates the index and advances the asset revision.
    eastl::unordered_map<Pitaya::Core::GUID, std::filesystem::path> affected;
    for (const auto& change : changes)
    {
        if (change.Type == Pitaya::IO::FileChangeType::Invalid)
            continue;
        if (change.Type == Pitaya::IO::FileChangeType::Rescan)
        {
            sourceIndex.CollectAll(affected);
            continue;
        }
        if (change.Type == Pitaya::IO::FileChangeType::Renamed)
            sourceIndex.FindDependents(change.Previous, affected, change.Path);
        sourceIndex.FindDependents(change.Path, affected);
    }
    ReloadSources(affected);
}
void Pitaya::Asset::AssetHub::Synchronize(Pitaya::Core::PassKey<Pitaya::Engine::Engine>)
{
    while (!results.empty())
    {
        const auto& result = results.front();
        switch (result.Type)
        {
            case Pitaya::Render::ResourceType::Texture: Publish<Texture>(result); break;
            case Pitaya::Render::ResourceType::Shader: Publish<Shader>(result); break;
            case Pitaya::Render::ResourceType::Mesh: Publish<Mesh>(result); break;
            case Pitaya::Render::ResourceType::RenderTarget: Publish<RenderTarget>(result); break;
            case Pitaya::Render::ResourceType::SkyBox: Publish<SkyBox>(result); break;
            default: break;
        }
        results.pop();
    }
    if (pending.empty())
        completed.PopAll(pending);

    // Only integrate a snapshot. Jobs scheduled here can finish on the next frame.
    Pitaya::Core::InvokeWithTimeBudget([this] { return pending.empty(); }, [this]
    {
        auto& result = pending.front();
        (this->*result.Publish)(std::move(result));
        pending.pop();
    }, std::chrono::milliseconds(2));
    ResolveMaterials();
    requests.Dispatch();
    CollectUnused();
}

void Pitaya::Asset::AssetHub::CollectUnused()
{
    ++frame;
    // Stable cost even if the project has thousands of live assets.
    const size_t budget = std::min<size_t>(candidates.size(), 64);
    for (size_t i = 0; i < budget && !candidates.empty(); ++i)
    {
        if (cursor >= candidates.size())
            cursor = 0;
        auto& candidate = candidates[cursor];
        if ((this->*candidate.Collect)(candidate))
        {
            candidate = candidates.back();
            candidates.pop_back();
        }
        else
        {
            ++cursor;
        }
    }
}
bool Pitaya::Asset::AssetHub::ReloadAsset(const Pitaya::Core::GUID& id)
{
    std::filesystem::path file;
    if (!acceptingRequests || !registry.GetAssetPathByGUID(id, file, true))
        return false;

    eastl::unordered_map<Pitaya::Core::GUID, std::filesystem::path> affected;
    affected.emplace(id, file);
    sourceIndex.FindDependents(file, affected);
    return ReloadSources(affected);
}
bool Pitaya::Asset::AssetHub::ReloadSources(const eastl::unordered_map<Pitaya::Core::GUID, std::filesystem::path>& affected)
{
    bool scheduled = false;
    for (const auto& [id, path] : affected)
    {
        std::filesystem::path file;
        if (!path.empty())
        {
            scheduled |= ReloadSource(id, path);
        }
        else if (registry.GetAssetPathByGUID(id, file, true))
        {
            scheduled |= ReloadSource(id, file);
        }
    }
    return scheduled;
}
bool Pitaya::Asset::AssetHub::ReloadSource(const Pitaya::Core::GUID& id, const std::filesystem::path& file)
{
    bool scheduled = false;
    // An HDR source can be used as a texture and as a skybox.
    auto reload = [&]<AssetType T>()
    {
        auto* entry = cache.Find<T>(id);
        if (!entry || entry->BuiltIn)
            return;

        cache.Restart(entry);
        ScheduleCollection(entry);
        LoadSource<T>(id, file);
        scheduled = true;
    };
    reload.operator()<Texture>();
    reload.operator()<Shader>();
    reload.operator()<Mesh>();
    reload.operator()<Material>();
    reload.operator()<RenderTarget>();
    reload.operator()<SkyBox>();
    return scheduled;
}

template<AssetType T>
void Pitaya::Asset::AssetHub::LoadSource(const Pitaya::Core::GUID& id, const std::filesystem::path& path)
{
    const auto revision = cache.Find<T>(id)->Revision;
    sourceIndex.Track(id, path);
    Pitaya::Task::PostJob([queue = &completed, catalog = &registry, id, path, revision]
    {
        LoadResult result;
        result.Id = id;
        result.Revision = revision;
        result.Publish = &AssetHub::Integrate<T>;
        try
        {
            std::filesystem::path source;
            if (!Pitaya::IO::TransformToVirtualPath(path, {}, source) || !source.generic_u8string().starts_with(u8"project:/"))
            {
                result.Error = "Asset source is outside the project mount.";
            }
            else if (!catalog->VerifySource(id, path))
            {
                result.Error = "Asset moved without matching metadata.";
            }
            else if constexpr (std::is_same_v<T, Material>)
            {
                MaterialData data;
                if (Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(path.extension())) == ".mat" && data.DeserializeFromFile(path) && data.Shader)
                    result.Data = std::move(data);
            }
            else if constexpr (std::is_same_v<T, RenderTarget>)
            {
                RenderTarget data;
                if (Pitaya::Core::ToLower(Pitaya::Core::ToUTF8(path.extension())) == ".rt" && data.DeserializeFromFile(path))
                    result.Data = std::move(data);
            }
            else
            {
                Pitaya::Render::ResourceCommand command;
                command.Id = id;
                command.Type = GetResourceType<T>();
                // Keep the mount for Assimp and the fingerprint reader when resolving model dependencies.
                if (AssetLoader::Load(std::is_same_v<T, Mesh> ? source : path, command, result))
                {
                    if constexpr (std::is_same_v<T, Mesh>)
                    {
                        std::visit([&](auto& mesh)
                        {
                            if constexpr (requires { mesh.MaterialSources; })
                            {
                                result.Materials.resize(mesh.MaterialGUIDs.size());
                                for (size_t i = 0; i < result.Materials.size(); ++i)
                                {
                                    auto& slot = result.Materials[i];
                                    if (i < mesh.MaterialSources.size())
                                    {
                                        slot.Id = catalog->ResolveMaterial(path, mesh.MaterialSources[i], slot.Inline);
                                        if constexpr (requires { mesh.BoneCount; })
                                            slot.Inline.Shader = Shader::PBRSkinned;
                                    }
                                    else
                                    {
                                        slot.Id = mesh.MaterialGUIDs[i] ? mesh.MaterialGUIDs[i] : Material::PBR;
                                    }
                                }
                                mesh.MaterialSources.clear();
                                mesh.MaterialGUIDs.clear();
                            }
                        }, command.Data);
                    }
                    result.Data = std::move(command);
                }
            }
            if (result.Error.empty() && std::holds_alternative<std::monostate>(result.Data))
                result.Error = "Could not load " + Pitaya::Core::ToUTF8(path);
        }
        catch (const std::exception& error)
        {
            result.Error = error.what();
        }
        queue->Push(std::move(result));
    }, "AssetLoader");
}

template void Pitaya::Asset::AssetHub::LoadSource<Pitaya::Asset::Texture>(const Pitaya::Core::GUID&, const std::filesystem::path&);
template void Pitaya::Asset::AssetHub::LoadSource<Pitaya::Asset::Shader>(const Pitaya::Core::GUID&, const std::filesystem::path&);
template void Pitaya::Asset::AssetHub::LoadSource<Pitaya::Asset::Mesh>(const Pitaya::Core::GUID&, const std::filesystem::path&);
template void Pitaya::Asset::AssetHub::LoadSource<Pitaya::Asset::Material>(const Pitaya::Core::GUID&, const std::filesystem::path&);
template void Pitaya::Asset::AssetHub::LoadSource<Pitaya::Asset::RenderTarget>(const Pitaya::Core::GUID&, const std::filesystem::path&);
template void Pitaya::Asset::AssetHub::LoadSource<Pitaya::Asset::SkyBox>(const Pitaya::Core::GUID&, const std::filesystem::path&);

template<AssetType T>
void Pitaya::Asset::AssetHub::Integrate(LoadResult&& result)
{
    auto* entry = cache.Find<T>(result.Id);
    if (!entry || entry->Revision != result.Revision)
        return;

    if (!result.Error.empty() || std::holds_alternative<std::monostate>(result.Data))
    {
        // Keep the previous dependencies and listen for newly missing files as well.
        std::filesystem::path source;
        if (registry.GetAssetPathByGUID(result.Id, source, true))
            sourceIndex.Track(result.Id, source);
        sourceIndex.UpdateDependencies(result.Id, std::move(result.Dependencies), false);
        entry->Fail();
        Pitaya::Log::Error("Asset {} failed: {}", result.Id.ToString(), result.Error);
        return;
    }

    if constexpr (std::is_same_v<T, Mesh> || std::is_same_v<T, Shader> || std::is_same_v<T, Texture>)
        sourceIndex.UpdateDependencies(result.Id, std::move(result.Dependencies), true, result.NamedStages);

    if constexpr (std::is_same_v<T, Material>)
    {
        PrepareMaterial(entry, std::move(std::get<MaterialData>(result.Data)));
    }
    else if constexpr (std::is_same_v<T, RenderTarget>)
    {
        auto& target = std::get<RenderTarget>(result.Data);
        *entry->Pending = target;
        Prepare(entry, { Pitaya::Import::RenderTargetImportResult{ result.Id, target.SceneFrameBufferSpecification,
            target.PingPongFrameBufferSpecification, target.FinalFrameBufferSpecification } });
    }
    else
    {
        if constexpr (std::is_same_v<T, Mesh>)
        {
            entry->Pending->Materials.reserve(result.Materials.size());
            for (const auto& slot : result.Materials)
                entry->Pending->Materials.emplace_back(slot.Id ? LoadAsset<Material>(slot.Id) : CreateInlineMaterial(slot.Inline));
        }
        Prepare(entry, std::move(std::get<Pitaya::Render::ResourceCommand>(result.Data)));
    }
}

void Pitaya::Asset::AssetHub::PrepareMaterial(Pitaya::Asset::AssetEntry<Material>* entry, MaterialData data)
{
    entry->Pending->Shader = LoadAsset<Shader>(data.Shader);
    waitingMaterials.push_back({ entry->GUID, entry->Revision, std::move(data) });
}
void Pitaya::Asset::AssetHub::ResolveMaterials()
{
    // A shader is required. Texture and mesh material slots have independent fallbacks.
    size_t count = 0;
    for (auto& pendingMaterial : waitingMaterials)
    {
        auto& [id, revision, data] = pendingMaterial;
        auto* entry = cache.Find<Material>(id);
        if (!entry || entry->Revision != revision)
            continue;

        const auto& shader = entry->Pending->Shader;
        if (shader.IsReady())
        {
            entry->Pending->Apply(data, shader->ParamLayout);
            Retire(entry);
            entry->Publish();
        }
        else if (shader.GetState() == Pitaya::Asset::AssetStatus::Loading)
        {
            if (&waitingMaterials[count] != &pendingMaterial)
                waitingMaterials[count] = std::move(pendingMaterial);
            ++count;
        }
        else
        {
            entry->Fail();
            Pitaya::Log::Error("Material {} has no usable shader.", id.ToString());
        }
    }
    waitingMaterials.resize(count);
}
Pitaya::Asset::AssetRef<Pitaya::Asset::Material> Pitaya::Asset::AssetHub::CreateInlineMaterial(const MaterialData& data)
{
    // Inline materials belong to this mesh revision. Never replace a user-authored .mat.
    auto* entry = cache.Insert<Material>(Pitaya::Core::GUID::New());
    if (!entry)
        return LoadAsset<Material>(Material::PBR);

    ScheduleCollection(entry);
    PrepareMaterial(entry, data);
    return Pitaya::Asset::AssetRef<Material>(entry);
}

template<AssetType T>
void Pitaya::Asset::AssetHub::Prepare(Pitaya::Asset::AssetEntry<T>* entry, Pitaya::Render::ResourceCommand&& command)
{
    command.Id = entry->GUID;
    command.Revision = entry->Revision;
    command.Type = GetResourceType<T>();

    auto* asset = entry->Pending;
    if constexpr (std::is_same_v<T, Mesh>)
    {
        std::visit([&](auto& data)
        {
            if constexpr (requires { data.MaterialGUIDs; })
            {
                asset->BoundingBox = data.BoundingBox;
                asset->SubMeshs = std::move(data.SubMeshs);
                if constexpr (requires { data.BoneCount; })
                {
                    asset->Type = Pitaya::Graphic::MeshType::SkinnedMesh;
                    asset->BoneCount = data.BoneCount;
                    asset->BoneInverseMatrices = std::move(data.BoneInverseMatrices);
                }
            }
        }, command.Data);
    }
    if constexpr (std::is_same_v<T, Texture>)
    {
        if (auto* data = std::get_if<Pitaya::Import::Texture2DImportResult>(&command.Data))
        {
            asset->Usage = data->Usage;
        }
        else
        {
            asset->Usage = std::get<Pitaya::Import::TextureCubemapImportResult>(command.Data).Usage;
            asset->Type = Pitaya::Graphic::TextureType::TextureCubemap;
        }
    }
    if constexpr (std::is_same_v<T, Shader>)
    {
        auto& layout = std::get<Pitaya::Import::ShaderImportResult>(command.Data).ParamLayout;
        asset->ParamLayout = layout.Slots.empty() ? MaterialData::CreateLayout() : std::move(layout);
    }

    entry->RenderState = Pitaya::Asset::RenderResourceState::Pending;
    commands.push_back(std::move(command));
}

template<AssetType T>
void Pitaya::Asset::AssetHub::Publish(const Pitaya::Render::ResourceResult& result)
{
    auto* entry = cache.Find<T>(result.Id);
    if (!entry || entry->Revision != result.Revision || !entry->Pending)
    {
        if (result.Success)
            commands.push_back({ result.Handles, result.Id, result.Revision, result.Type });
        return;
    }

    if (!result.Success)
    {
        entry->Fail();
        Pitaya::Log::Error("GPU build failed for asset {}", result.Id.ToString());
        return;
    }

    auto* asset = entry->Pending;
    const auto& handles = result.Handles;
    if constexpr (std::is_same_v<T, Mesh>)
        asset->VertexArrayHandle = handles.VertexArrayHandle;
    if constexpr (std::is_same_v<T, Texture>)
    {
        if (asset->Type == Pitaya::Graphic::TextureType::Texture2D)
            asset->Texture2DHandle = handles.Texture2DHandle;
        else
            asset->TextureCubemapHandle = handles.TextureCubemapHandle;
    }
    if constexpr (std::is_same_v<T, Shader>)
    {
        asset->ShaderHandle = handles.ShaderHandle;
        // Remap live values while the old layout is still available. Failed GPU builds never get here.
        if (entry->Data)
        {
            for (const auto& [id, owner] : cache.Entries<Material>())
            {
                auto* material = owner->Data;
                if (material && material->Shader.Get() == entry->Data)
                {
                    auto data = material->ToData();
                    material->Apply(data, asset->ParamLayout);
                }
            }
        }
    }
    if constexpr (std::is_same_v<T, RenderTarget>)
    {
        asset->SceneFrameBufferHandle = handles.SceneFrameBufferHandle;
        asset->PingPongFrameBufferHandles = handles.PingPongFrameBufferHandles;
        asset->FinalFrameBufferHandle = handles.FinalFrameBufferHandle;
    }
    if constexpr (std::is_same_v<T, SkyBox>)
    {
        asset->EquirectHandle = handles.EquirectHandle;
        asset->EnvCubemapHandle = handles.EnvCubemapHandle;
        asset->IrradianceHandle = handles.IrradianceHandle;
        asset->PrefilteredHandle = handles.PrefilteredHandle;
    }
    Retire(entry);
    cache.SetHandles<T>(result.Id, handles);
    entry->Publish();
}

void Pitaya::Asset::AssetHub::InitializeBuiltIns()
{
    //White Texture
    do
    {
        auto& entry = *cache.Insert<Texture>(Texture::White, true);
        Pitaya::Import::Texture2DImportResult result;
        result.Width = 1;
        result.Height = 1;
        result.Channels = 4;
        result.IsGenerateMipmap = false;
        result.Usage = Pitaya::Asset::TextureUsage::Color;
        result.isNearest = true;
        result.Data = { 255, 255, 255, 255 };	// Solid white texture
        result.GUID = Pitaya::Asset::Texture::White;
        Prepare(&entry, { std::move(result) });
    } while (false);

    //Black Texture
    do
    {
        auto& entry = *cache.Insert<Texture>(Texture::Black, true);
        Pitaya::Import::Texture2DImportResult result;
        result.Width = 1;
        result.Height = 1;
        result.Channels = 4;
        result.IsGenerateMipmap = false;
        result.Usage = Pitaya::Asset::TextureUsage::Color;
        result.isNearest = true;
        result.Data = { 0, 0, 0, 255 };
        result.GUID = Pitaya::Asset::Texture::Black;
        Prepare(&entry, { std::move(result) });
    } while (false);

    //FlatNormal Texture
    do
    {
        auto& entry = *cache.Insert<Texture>(Texture::FlatNormal, true);
        Pitaya::Import::Texture2DImportResult result;
        result.Width = 1;
        result.Height = 1;
        result.Channels = 4;
        result.IsGenerateMipmap = false;
        result.Usage = Pitaya::Asset::TextureUsage::Linear;
        result.isNearest = true;
        result.Data = { 128, 128, 255, 255 };
        result.GUID = Pitaya::Asset::Texture::FlatNormal;
        Prepare(&entry, { std::move(result) });
    } while (false);

    //PBR Static Shader
    do
    {
        auto& entry = *cache.Insert<Shader>(Shader::PBRStatic, true);
        Pitaya::Import::ShaderImportResult result;
        {
            auto vsRc = Pitaya::Core::LoadBuiltInRC(IDR_PBR_STATIC_VERTEX_SHADER);
            auto fsRc = Pitaya::Core::LoadBuiltInRC(IDR_PBR_STATIC_FRAGMENT_SHADER);
            result.VertexSource.assign(static_cast<const char*>(vsRc.data), vsRc.size);
            result.FragmentSource.assign(static_cast<const char*>(fsRc.data), fsRc.size);
        }
        result.Type = Pitaya::Graphic::Shader::VF;
        result.GUID = Pitaya::Asset::Shader::PBRStatic;
        Prepare(&entry, { std::move(result) });
    } while (false);

    //PBR Skinned Shader
    do
    {
        auto& entry = *cache.Insert<Shader>(Shader::PBRSkinned, true);
        Pitaya::Import::ShaderImportResult result;
        {
            auto vsRc = Pitaya::Core::LoadBuiltInRC(IDR_PBR_SKINNED_VERTEX_SHADER);
            auto fsRc = Pitaya::Core::LoadBuiltInRC(IDR_PBR_SKINNED_FRAGMENT_SHADER);
            result.VertexSource.assign(static_cast<const char*>(vsRc.data), vsRc.size);
            result.FragmentSource.assign(static_cast<const char*>(fsRc.data), fsRc.size);
        }
        result.Type = Pitaya::Graphic::Shader::VF;
        result.GUID = Pitaya::Asset::Shader::PBRSkinned;
        Prepare(&entry, { std::move(result) });
    } while (false);

    //PBR Material
    do
    {
        auto& entry = *cache.Insert<Material>(Material::PBR, true);
        PrepareMaterial(&entry, MaterialData{});
    } while (false);

    //Cube Mesh
    do
    {
        auto& entry = *cache.Insert<Mesh>(Mesh::Cube, true);
        Pitaya::Import::StaticMeshImportResult result;
        result.GUID = Pitaya::Asset::Mesh::Cube;
        result.IsValid = true;
        eastl::vector<Pitaya::Import::StaticMeshVertex> vertices =
        {
            // Front face (+Z)
            {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{ 0.5f, -0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{ 0.5f,  0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{-0.5f,  0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},

            // Back face (-Z)
            {{ 0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f, 1.0f}},
            {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f, 1.0f}},
            {{-0.5f,  0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 0.0f, 0.0f, 1.0f}},
            {{ 0.5f,  0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f}, {-1.0f, 0.0f, 0.0f, 1.0f}},

            // Left face (-X)
            {{-0.5f, -0.5f, -0.5f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 1.0f}},
            {{-0.5f, -0.5f,  0.5f}, {-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 1.0f}},
            {{-0.5f,  0.5f,  0.5f}, {-1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 1.0f}},
            {{-0.5f,  0.5f, -0.5f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 1.0f}},

            // Right face (+X)
            {{ 0.5f, -0.5f,  0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, -1.0f, 1.0f}},
            {{ 0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, -1.0f, 1.0f}},
            {{ 0.5f,  0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, -1.0f, 1.0f}},
            {{ 0.5f,  0.5f,  0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, -1.0f, 1.0f}},

            // Top face (+Y)
            {{-0.5f,  0.5f,  0.5f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{ 0.5f,  0.5f,  0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{ 0.5f,  0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{-0.5f,  0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},

            // Bottom face (-Y)
            {{-0.5f, -0.5f, -0.5f}, {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{ 0.5f, -0.5f, -0.5f}, {0.0f, -1.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{ 0.5f, -0.5f,  0.5f}, {0.0f, -1.0f, 0.0f}, {1.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{-0.5f, -0.5f,  0.5f}, {0.0f, -1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}} };
        result.Vertices.resize(vertices.size() * 12);
        std::memcpy(result.Vertices.data(), vertices.data(), vertices.size() * sizeof(Pitaya::Import::StaticMeshVertex));
        for (uint32_t i = 0; i < 6; ++i)
        {
            uint32_t start = i * 4;
            result.Indices.push_back(start + 0);	// First triangle
            result.Indices.push_back(start + 1);
            result.Indices.push_back(start + 2);
            result.Indices.push_back(start + 2);	// Second triangle
            result.Indices.push_back(start + 3);
            result.Indices.push_back(start + 0);
        }
        result.BoundingBox.Min = glm::vec3(-0.5f);
        result.BoundingBox.Max = glm::vec3(0.5f);
        Pitaya::Graphic::SubMesh sub;
        sub.BaseIndex = 0;
        sub.BaseVertex = 0;
        sub.IndexCount = 36;
        sub.MaterialIndex = 0;
        sub.BoundingBox = result.BoundingBox;
        result.SubMeshs.push_back(sub);
        result.VertexLayout = {
            { Pitaya::Graphic::ShaderVariableType::Float3, 0 },
            { Pitaya::Graphic::ShaderVariableType::Float3, 1 },
            { Pitaya::Graphic::ShaderVariableType::Float2, 2 },
            { Pitaya::Graphic::ShaderVariableType::Float4, 3 } };
        entry.Pending->Materials.emplace_back(LoadAsset<Material>(Material::PBR));
        Prepare(&entry, { std::move(result) });
    } while (false);

    //Panel Mesh
    do
    {
        auto& entry = *cache.Insert<Mesh>(Mesh::Panel, true);
        Pitaya::Import::StaticMeshImportResult result;
        result.GUID = Pitaya::Asset::Mesh::Panel;
        result.IsValid = true;
        eastl::vector<Pitaya::Import::StaticMeshVertex> vertices =
        {
            // Position            | Normal          | UV          | Tangent (Handedness 1.0)
            {{-0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{ 0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{ 0.5f,  0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
            {{-0.5f,  0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}}
        };
        result.Vertices.resize(vertices.size() * 12);
        std::memcpy(result.Vertices.data(), vertices.data(), vertices.size() * sizeof(Pitaya::Import::StaticMeshVertex));
        result.Indices = { 0, 1, 2, 2, 3, 0 };
        Pitaya::Graphic::SubMesh sub;
        sub.IndexCount = 6;
        sub.BaseIndex = 0;
        sub.BaseVertex = 0;
        sub.MaterialIndex = 0;
        sub.BoundingBox = { {-0.5f, -0.5f, 0.0f}, {0.5f, 0.5f, 0.0f} };
        result.SubMeshs.push_back(sub);
        result.VertexLayout = {
            { Pitaya::Graphic::ShaderVariableType::Float3, 0 },
            { Pitaya::Graphic::ShaderVariableType::Float3, 1 },
            { Pitaya::Graphic::ShaderVariableType::Float2, 2 },
            { Pitaya::Graphic::ShaderVariableType::Float4, 3 } };
        result.BoundingBox = sub.BoundingBox;
        entry.Pending->Materials.emplace_back(LoadAsset<Material>(Material::PBR));
        Prepare(&entry, { std::move(result) });
    } while (false);

    //Sphere Mesh
    do
    {
        auto& entry = *cache.Insert<Mesh>(Mesh::Sphere, true);

        Pitaya::Import::StaticMeshImportResult result;
        result.GUID = Pitaya::Asset::Mesh::Sphere;
        result.IsValid = true;

        // Generate a UV sphere with counterclockwise winding.
        eastl::vector<Pitaya::Import::StaticMeshVertex> vertices;
        constexpr const float radius = 0.5f;           // Sphere radius
        constexpr const uint32_t sectorCount = 36;     // Longitudinal segments
        constexpr const uint32_t stackCount = 18;      // Latitudinal segments
        constexpr const float PI = 3.14159265359f;

        float sectorStep = 2.0f * PI / sectorCount;
        float stackStep = PI / stackCount;

        // Generate positions, normals, UVs and tangents.
        for (uint32_t i = 0; i <= stackCount; ++i)
        {
            // Latitude decreases from +PI/2 at the north pole to -PI/2 at the south pole.
            float stackAngle = PI / 2.0f - i * stackStep;
            float xz = radius * std::cos(stackAngle);
            float y = radius * std::sin(stackAngle);

            for (uint32_t j = 0; j <= sectorCount; ++j)
            {
                float sectorAngle = j * sectorStep;

                float x = xz * std::sin(sectorAngle);
                float z = xz * std::cos(sectorAngle);

                glm::vec3 position = { x, y, z };
                glm::vec3 normal = { x / radius, y / radius, z / radius };

                // U runs from 0 to 1 around the sphere. V runs from 1 at the top to 0 at the bottom.
                float u = (float)j / sectorCount;
                float v = 1.0f - (float)i / stackCount;
                glm::vec2 uv = { u, v };

                // The tangent follows the direction of increasing U along each ring.
                glm::vec3 tangentDir = { std::cos(sectorAngle), 0.0f, -std::sin(sectorAngle) };
                glm::vec4 tangent = { tangentDir.x, tangentDir.y, tangentDir.z, 1.0f };

                vertices.push_back({ position, normal, uv, tangent });
            }
        }

        // Emit triangle indices in counterclockwise order.
        for (uint32_t i = 0; i < stackCount; ++i)
        {
            for (uint32_t j = 0; j < sectorCount; ++j)
            {
                uint32_t first = (i * (sectorCount + 1)) + j;
                uint32_t second = first + sectorCount + 1;

                // Skip the triangle that collapses at the north pole.
                if (i != 0)
                {
                    // CCW winding (top left -> bottom left -> top right)
                    result.Indices.push_back(first);
                    result.Indices.push_back(second);
                    result.Indices.push_back(first + 1);
                }

                // Skip the triangle that collapses at the south pole.
                if (i != (stackCount - 1))
                {
                    // CCW winding (top right -> bottom left -> bottom right)
                    result.Indices.push_back(first + 1);
                    result.Indices.push_back(second);
                    result.Indices.push_back(second + 1);
                }
            }
        }
        // Pack the vertices into the same flat buffer layout as the cube.
        result.Vertices.resize(vertices.size() * 12); // 12 floats per vertex (position 3, normal 3, UV 2, tangent 4)
        std::memcpy(result.Vertices.data(), vertices.data(), vertices.size() * sizeof(Pitaya::Import::StaticMeshVertex));

        // Set the bounds directly from the sphere radius.
        result.BoundingBox.Min = glm::vec3(-radius);
        result.BoundingBox.Max = glm::vec3(radius);

        // Use a single submesh for the entire sphere.
        Pitaya::Graphic::SubMesh sub;
        sub.BaseIndex = 0;
        sub.BaseVertex = 0;
        sub.IndexCount = static_cast<uint32_t>(result.Indices.size());
        sub.MaterialIndex = 0;
        sub.BoundingBox = result.BoundingBox;
        result.SubMeshs.push_back(sub);
        result.VertexLayout = {
            { Pitaya::Graphic::ShaderVariableType::Float3, 0 },    // Pos
            { Pitaya::Graphic::ShaderVariableType::Float3, 1 },    // Normal
            { Pitaya::Graphic::ShaderVariableType::Float2, 2 },    // UV
            { Pitaya::Graphic::ShaderVariableType::Float4, 3 } };     // Tangent
        entry.Pending->Materials.emplace_back(LoadAsset<Material>(Material::PBR));

        // Submit the sphere for upload.
        Prepare(&entry, { std::move(result) });
    } while (false);

    //Default SkyBox
    do
    {
        auto& entry = *cache.Insert<SkyBox>(SkyBox::Default, true);
        auto rc = Pitaya::Core::LoadBuiltInRC(IDR_SKYBOX_HDR);
        Pitaya::Import::SkyBoxImportResult result;
        if (!rc.data || !Pitaya::Import::Import(Pitaya::Asset::SkyBox::Default, rc.data, rc.size, true, result))
        {
            entry.Fail();
            break;
        }
        Prepare(&entry, { std::move(result) });
    } while (false);
}
