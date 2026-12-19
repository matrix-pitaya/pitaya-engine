#include<Import/TextureImporter/Backend/StbImage/StbImageTextureImporter.h>
#include<Import/TextureImporter/Backend/StbImage/stb_image.h>
#include<Log/Common/FuncTable.h>

bool Pitaya::Import::StbImageTextureImporter::Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, bool isFlipVerticallyOnLoad, bool isGenerateMipmap, Pitaya::Import::Texture2DImportResult& out)
{
    const auto filePath = file.string();

    // 启发式 Usage 推断（用户可在 Editor 显式覆盖）：
    //   stbi_is_hdr 检测 Radiance .hdr 文件头 → HDR
    //   其他 → Color（即 sRGB）
    // 注意：stb 不解析 sRGB/Linear 元信息，Normal/Metallic/Roughness/AO 等"数据类"贴图
    // 默认会被推断为 Color，PBR 时需调用方显式设为 Linear。
    // 注意：当前路径仍走 stbi_load (8-bit)，HDR 数据会被截断；阶段 5 IBL 上线前切 stbi_loadf。
    const bool isHDR = stbi_is_hdr(filePath.c_str()) != 0;
    stbi_set_flip_vertically_on_load(isFlipVerticallyOnLoad);
    unsigned char* data = stbi_load(filePath.c_str(),
        &out.Width, &out.Height, &out.Channels, 4);
    if (!data)
    {
        Pitaya::Log::Error("stbimage load fail GUID:{} path:{}", guid.ToString(), filePath);
        return false;
    }

    const auto guidText = guid.ToString();
    Pitaya::Log::Info("stbimage load data success GUID:{} path:{}", guidText, filePath);
    size_t totalByteSize = static_cast<size_t>(out.Width) * static_cast<size_t>(out.Height) * 4;
    out.Data.clear();
    out.Data.resize(totalByteSize);
    std::memcpy(out.Data.data(), data, totalByteSize);
    stbi_image_free(data);
    Pitaya::Log::Info("stbimage free data success GUID:{} path:{}", guidText, filePath);

    out.isNearest = false;
    out.Usage = isHDR ? Pitaya::Asset::TextureUsage::HDR : Pitaya::Asset::TextureUsage::Color;
    out.IsGenerateMipmap = isGenerateMipmap;
    out.GUID = guid;
    return true;
}
bool Pitaya::Import::StbImageTextureImporter::Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, const eastl::vector<std::filesystem::path>& paths,bool isFlipVerticallyOnLoad, bool isGenerateMipmap, Pitaya::Import::TextureCubemapImportResult& out)
{
    if (paths.size() < 6) { return false; }

    const auto filePath = file.string();
    const auto guidText = guid.ToString();
    bool isHDR = false;

    stbi_set_flip_vertically_on_load(isFlipVerticallyOnLoad);
    for (uint32_t i = 0; i < 6; i++)
    {
        const auto facePath = paths[i].string();
        if (i == 0) { isHDR = stbi_is_hdr(facePath.c_str()) != 0; }
        unsigned char* data = stbi_load(facePath.c_str(),
            &out.Width[i], &out.Height[i], &out.Channels[i], 4);
        if (!data)
        {
            Pitaya::Log::Error("stbimage load fail in cubemap GUID:{} path:{}", guidText, filePath);
            return false;
        }

        Pitaya::Log::Info("stbimage load data success GUID:{} path:{}", guidText, filePath);
        size_t totalByteSize = static_cast<size_t>(out.Width[i]) * static_cast<size_t>(out.Height[i]) * 4;
        out.Data[i].clear();
        out.Data[i].resize(totalByteSize);
        std::memcpy(out.Data[i].data(), data, totalByteSize);
        stbi_image_free(data);
        Pitaya::Log::Info("stbimage free data success GUID:{} path:{}", guidText, filePath);
    }

    out.isNearest = false;
    out.Usage = isHDR ? Pitaya::Asset::TextureUsage::HDR : Pitaya::Asset::TextureUsage::Color;
    out.IsGenerateMipmap = isGenerateMipmap;
    out.GUID = guid;
    return true;
}
bool Pitaya::Import::StbImageTextureImporter::Import(Pitaya::Core::GUID guid, const std::filesystem::path& file, bool isFlipVerticallyOnLoad, SkyBoxImportResult& out)
{
    stbi_set_flip_vertically_on_load(isFlipVerticallyOnLoad);
    float* pixels = stbi_loadf(file.string().c_str(), &out.Width, &out.Height, nullptr, 4);
    if (!pixels)
    {
        Pitaya::Log::Error("stbimage load hdr fail GUID:{} path:{}", guid.ToString(), file.string());
        return false;
    }

    size_t floatCount = static_cast<size_t>(out.Width) * static_cast<size_t>(out.Height) * 4;
    out.Data.assign(pixels, pixels + floatCount);
    stbi_image_free(pixels);
    out.GUID = guid;
    return true;
}
bool Pitaya::Import::StbImageTextureImporter::Import(Pitaya::Core::GUID guid, const void* data, size_t size, bool isFlipVerticallyOnLoad, SkyBoxImportResult& out)
{
    stbi_set_flip_vertically_on_load(isFlipVerticallyOnLoad);
    float* pixels = stbi_loadf_from_memory(static_cast<const stbi_uc*>(data), static_cast<int>(size),
        &out.Width, &out.Height, nullptr, 4);
    if (!pixels)
    {
        Pitaya::Log::Error("stbimage load hdr from memory fail GUID:" + guid.ToString());
        return false;
    }

    size_t floatCount = static_cast<size_t>(out.Width) * static_cast<size_t>(out.Height) * 4;
    out.Data.assign(pixels, pixels + floatCount);
    stbi_image_free(pixels);
    out.GUID = guid;
    return true;
}

