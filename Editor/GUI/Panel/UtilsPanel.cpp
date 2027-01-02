#include<Editor/GUI/Panel/UtilsPanel.h>
#include<Editor/GUI/Utils/Layout.h>
#include<Editor/GUI/FileDialog/Tinyfiledialogs/tinyfiledialogs.h>
#include<Editor/Editor.h>
#include<Log/Common/FuncTable.h>
#include<Import/Import.h>
#include<Core/Utils/Path.h>
#include<Core/Utils/String.h>
#include<IO/Common/FuncTable.h>

#include<filesystem>
#include<type_traits>

namespace
{
	// Bake imported OBJ meshes into binary .war files for offline storage.
	bool OfflinePreBaking_StaticMesh(const Pitaya::Import::StaticMeshImportResult& result, const std::filesystem::path& warPath)
	{
		Pitaya::IO::FileWriter out;
		if (Pitaya::IO::OpenWrite(warPath, out) != Pitaya::IO::FileResult::Success)
			return false;

		const auto writeArray = [&](const auto& items)
		{
			if (items.size() > UINT32_MAX)
				return false;
			const uint32_t count = static_cast<uint32_t>(items.size());
			if (!out.Write(&count, sizeof(count)))
				return false;

			if constexpr (std::is_same_v<std::remove_cvref_t<decltype(items.front())>, Pitaya::Core::GUID>)
			{
				for (const auto& id : items)
				{
					if (!out.Write(id.GetWords().data(), sizeof(id.GetWords())))
						return false;
				}
				return true;
			}
			else
			{
				return out.Write(items.data(), count * sizeof(*items.data()));
			}
		};

		return out.Write(result.GUID.GetWords().data(), sizeof(result.GUID.GetWords())) &&
			out.Write(&result.IsValid, sizeof(result.IsValid)) &&
			out.Write(&result.BoundingBox, sizeof(result.BoundingBox)) &&
			writeArray(result.Vertices) && writeArray(result.Indices) &&
			writeArray(result.SubMeshs) && writeArray(result.MaterialGUIDs) &&
			out.Commit() == Pitaya::IO::FileResult::Success;
	}
    bool OfflinePreBaking_HDR(const std::filesystem::path& hdrPath, const std::filesystem::path& warPath)
    {
        Pitaya::Import::TextureImportSettings settings;
        settings.GenerateMipmap = false;

        Pitaya::Import::Texture2DImportResult result;
        if (!Pitaya::Import::Import(Pitaya::Core::GUID(), hdrPath, true, settings, result))
        {
            Pitaya::Log::Error("offline prebaking HDR fail, path:{}", Pitaya::Core::ToUTF8(hdrPath));
            return false;
        }

        Pitaya::IO::FileWriter out;
        if (result.Data.size() > UINT32_MAX || Pitaya::IO::OpenWrite(warPath, out) != Pitaya::IO::FileResult::Success)
            return false;

        const uint32_t dataByteSize = static_cast<uint32_t>(result.Data.size());
        return out.Write(result.GUID.GetWords().data(), sizeof(result.GUID.GetWords())) &&
            out.Write(&result.Width, sizeof(result.Width)) &&
            out.Write(&result.Height, sizeof(result.Height)) &&
            out.Write(&result.Channels, sizeof(result.Channels)) &&
            out.Write(&result.IsGenerateMipmap, sizeof(result.IsGenerateMipmap)) &&
            out.Write(&result.Usage, sizeof(result.Usage)) &&
            out.Write(&result.isNearest, sizeof(result.isNearest)) &&
            out.Write(&dataByteSize, sizeof(dataByteSize)) &&
            out.Write(result.Data.data(), dataByteSize) &&
            out.Commit() == Pitaya::IO::FileResult::Success;
    }
}

void Pitaya::Editor::UtilsPanel::OnImGuiRender()
{
    constexpr const char* tabs[] = { "Offline PreBaking Tool" };
    DrawSettingsLayout("UtilsSplit", tabs, selectedSettingsTab, [this]
        {
            DrawOfflinePreBakingTool();
        });
}
void Pitaya::Editor::UtilsPanel::DrawOfflinePreBakingTool()
{
    static char inputObjPath[512] = { };
    static char outputPath[512] = { };

    ImGui::TextUnformatted("Hdr to War Tool");
    ImGui::Separator();
    ImGui::Spacing();

    const auto drawPath = []<std::size_t N>(const char* label, char (&path)[N])
        {
            const auto& style = ImGui::GetStyle();
            const float browseWidth = ImGui::CalcTextSize("Browse...").x + 2.0f * style.FramePadding.x;
            const float minWidth = ImGui::GetFontSize() * 6.0f + style.ItemSpacing.x + browseWidth;
            DrawFieldLabel(label, minWidth, ImGui::CalcTextSize("Output War File").x + style.ItemSpacing.x);

            ImGui::PushID(label);
            const bool sameLine = ImGui::GetContentRegionAvail().x >= minWidth;
            ImGui::SetNextItemWidth(sameLine ? -browseWidth - style.ItemSpacing.x : -1.0f);
            ImGui::InputText("##Path", path, sizeof(path));
            if (sameLine)
                ImGui::SameLine();
            const bool browse = ImGui::Button("Browse...");
            ImGui::PopID();
            return browse;
        };

    if (drawPath("Input Hdr File", inputObjPath))
    {
        const char* filterPatterns[1] = { "*.hdr" };
        const char* selectedPath = tinyfd_openFileDialog(
            "请选择要转换的 .hdr 文件", "", 1, filterPatterns, "OBJ Files (*.hdr)", 0);
        if (selectedPath) { Pitaya::Core::CopyStringToCharArray(selectedPath, inputObjPath); }
    }

    ImGui::Spacing();

    if (drawPath("Output War File", outputPath))
    {
        const char* filterPatterns[1] = { "*.war" };
        const char* savedPath = tinyfd_saveFileDialog(
            "请选择输出位置", "output.war", 1, filterPatterns, "WAR Files (*.war)");
        if (savedPath) { Pitaya::Core::CopyStringToCharArray(savedPath, outputPath); }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Offline PreBaking", ImVec2(std::min(240.0f, ImGui::GetContentRegionAvail().x), ImGui::GetFrameHeight() + 8.0f)))
    {
        if (inputObjPath[0] != '\0' && outputPath[0] != '\0')
        {
            if (!OfflinePreBaking_HDR(reinterpret_cast<const char8_t*>(inputObjPath), reinterpret_cast<const char8_t*>(outputPath)))
                Pitaya::Log::Error("Could not bake HDR file to {}", outputPath);
        }
    }
}
