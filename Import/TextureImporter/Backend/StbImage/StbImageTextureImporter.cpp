#include<Import/TextureImporter/Backend/StbImage/StbImageTextureImporter.h>
#include<Import/TextureImporter/Backend/StbImage/stb_image.h>
#include<IO/Common/FuncTable.h>
#include<eastl/finally.h>
#include<climits>
#include<cstring>

namespace
{
    bool DecodeRGBA(const std::filesystem::path& path, int& width, int& height, Pitaya::Asset::TextureUsage& usage, eastl::vector<uint8_t>& output)
    {
        eastl::vector<std::byte> file;
        if (Pitaya::IO::ReadBinary(path, file, INT_MAX) != Pitaya::IO::FileResult::Success || file.empty())
            return false;

        const auto* data = reinterpret_cast<const stbi_uc*>(file.data());
        const auto size = static_cast<int>(file.size());
        const bool hdr = stbi_is_hdr_from_memory(data, size) != 0;
        // RGBA16F is the destination format. The upload source is four 32-bit floats.
        void* pixels = hdr ? static_cast<void*>(stbi_loadf_from_memory(data, size, &width, &height, nullptr, 4))
                           : static_cast<void*>(stbi_load_from_memory(data, size, &width, &height, nullptr, 4));
        if (!pixels)
            return false;

        auto release = eastl::make_finally([pixels] { stbi_image_free(pixels); });
        const size_t bytes = static_cast<size_t>(width) * height * 4 * (hdr ? sizeof(float) : sizeof(uint8_t));
        if (bytes > UINT32_MAX)
            return false;

        output.resize(bytes);
        std::memcpy(output.data(), pixels, bytes);
        usage = hdr ? Pitaya::Asset::TextureUsage::HDR : Pitaya::Asset::TextureUsage::Color;
        return true;
    }
}

bool Pitaya::Import::StbImageTextureImporter::Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& file, bool isFlipVerticallyOnLoad, const TextureImportSettings& settings, Pitaya::Import::Texture2DImportResult& out)
{
    stbi_set_flip_vertically_on_load_thread(isFlipVerticallyOnLoad);
    if (!DecodeRGBA(file, out.Width, out.Height, out.Usage, out.Data))
        return false;

    // The decoder identifies HDR pixels. Only byte textures use the configured color space.
    if (out.Usage != Pitaya::Asset::TextureUsage::HDR)
    {
        if (settings.Usage != Pitaya::Asset::TextureUsage::Color && settings.Usage != Pitaya::Asset::TextureUsage::Linear)
            return false;
        out.Usage = settings.Usage;
    }

    out.Channels = 4;
    out.isNearest = settings.Nearest;
    out.IsGenerateMipmap = settings.GenerateMipmap;
    out.AddressMode = settings.AddressMode;
    out.GUID = guid;
    return true;
}
bool Pitaya::Import::StbImageTextureImporter::Import(const Pitaya::Core::GUID& guid, const std::filesystem::path&, const eastl::vector<std::filesystem::path>& paths, bool isFlipVerticallyOnLoad, bool isGenerateMipmap, Pitaya::Import::TextureCubemapImportResult& out)
{
    if (paths.size() != out.Data.size())
        return false;

    stbi_set_flip_vertically_on_load_thread(isFlipVerticallyOnLoad);
    for (size_t i = 0; i < paths.size(); ++i)
    {
        Pitaya::Asset::TextureUsage usage;
        if (!DecodeRGBA(paths[i], out.Width[i], out.Height[i], usage, out.Data[i]))
            return false;

        if (out.Width[i] != out.Height[i] || out.Width[i] != out.Width[0] || (i && usage != out.Usage))
            return false;

        out.Channels[i] = 4;
        out.Usage = usage;
    }

    out.isNearest = false;
    out.IsGenerateMipmap = isGenerateMipmap;
    out.GUID = guid;
    return true;
}
bool Pitaya::Import::StbImageTextureImporter::Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& file, bool isFlipVerticallyOnLoad, SkyBoxImportResult& out)
{
    eastl::vector<std::byte> bytes;
    if (Pitaya::IO::ReadBinary(file, bytes, INT_MAX) != Pitaya::IO::FileResult::Success)
        return false;

    return Import(guid, bytes.data(), bytes.size(), isFlipVerticallyOnLoad, out);
}
bool Pitaya::Import::StbImageTextureImporter::Import(const Pitaya::Core::GUID& guid, const void* data, size_t size, bool isFlipVerticallyOnLoad, SkyBoxImportResult& out)
{
    if (!data || !size || size > INT_MAX)
        return false;

    stbi_set_flip_vertically_on_load_thread(isFlipVerticallyOnLoad);
    auto* pixels = stbi_loadf_from_memory(static_cast<const stbi_uc*>(data), static_cast<int>(size),
        &out.Width, &out.Height, nullptr, 4);
    if (!pixels)
        return false;

    auto release = eastl::make_finally([pixels] { stbi_image_free(pixels); });
    const size_t count = static_cast<size_t>(out.Width) * out.Height * 4;
    if (count > UINT32_MAX / sizeof(float))
        return false;

    out.Data.assign(pixels, pixels + count);
    out.GUID = guid;
    return true;
}
