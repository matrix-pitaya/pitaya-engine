#pragma once

#include<Import/Common/ImportResult.h>
#include<Import/Common/TextureImportSettings.h>

#include<eastl/vector.h>
#include<filesystem>

namespace Pitaya::Import
{
	class TextureImporter
	{
	public:
		TextureImporter() = default;
		virtual ~TextureImporter() = default;

	public:
		virtual bool Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& file, bool isFlipVerticallyOnLoad, const TextureImportSettings& settings, Texture2DImportResult& out) = 0;
		virtual bool Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& file, const eastl::vector<std::filesystem::path>& paths, bool isFlipVerticallyOnLoad, bool isGenerateMipmap, TextureCubemapImportResult& out) = 0;
		virtual bool Import(const Pitaya::Core::GUID& guid, const std::filesystem::path& file, bool isFlipVerticallyOnLoad, SkyBoxImportResult& out) = 0;
		virtual bool Import(const Pitaya::Core::GUID& guid, const void* data, size_t size, bool isFlipVerticallyOnLoad, SkyBoxImportResult& out) = 0;
	};
}
