#include<Editor/GUI/Panel/UtilsPanel.h>
#include<Editor/GUI/Utils/Layout.h>
#include<Editor/GUI/FileDialog/Tinyfiledialogs/tinyfiledialogs.h>
#include<Editor/Editor.h>
#include<Log/Common/FuncTable.h>
#include<Import/Import.h>
#include<Core/Utils/String.h>

#include<filesystem>
#include<fstream>

namespace
{
	//离线预烘培用于将复杂模型的.obj格式 转化为二进制.war进行存储
	bool OfflinePreBaking_StaticMesh(const Pitaya::Import::StaticMeshImportResult& result, const std::filesystem::path& warPath)
	{
		std::ofstream out(warPath, std::ios::binary);
		if (!out.is_open()) { return false; }

		// 写基础信息
		out.write(reinterpret_cast<const char*>(&result.GUID), sizeof(Pitaya::Core::GUID));
		out.write(reinterpret_cast<const char*>(&result.IsValid), sizeof(bool));
		out.write(reinterpret_cast<const char*>(&result.BoundingBox), sizeof(Pitaya::Core::AABB));

		// 写入浮点顶点数组
		uint32_t vertexCount = static_cast<uint32_t>(result.Vertices.size());
		out.write(reinterpret_cast<const char*>(&vertexCount), sizeof(uint32_t));
		if (vertexCount > 0) { out.write(reinterpret_cast<const char*>(result.Vertices.data()), vertexCount * sizeof(float)); }

		// 写入索引数组
		uint32_t indexCount = static_cast<uint32_t>(result.Indices.size());
		out.write(reinterpret_cast<const char*>(&indexCount), sizeof(uint32_t));
		if (indexCount > 0) { out.write(reinterpret_cast<const char*>(result.Indices.data()), indexCount * sizeof(uint32_t)); }

		// 写入 SubMesh 数组 因为其内部只有基础数据所以直接写整块内存
		uint32_t subMeshCount = static_cast<uint32_t>(result.SubMeshs.size());
		out.write(reinterpret_cast<const char*>(&subMeshCount), sizeof(uint32_t));
		if (subMeshCount > 0) { out.write(reinterpret_cast<const char*>(result.SubMeshs.data()), subMeshCount * sizeof(Pitaya::Asset::Mesh::SubMesh)); }

		// 写入材质 GUID 数组
		uint32_t matCount = static_cast<uint32_t>(result.MaterialGUIDs.size());
		out.write(reinterpret_cast<const char*>(&matCount), sizeof(uint32_t));
		if (matCount > 0) { out.write(reinterpret_cast<const char*>(result.MaterialGUIDs.data()), matCount * sizeof(Pitaya::Core::GUID)); }

		out.close();
		return true;
	}
    bool OfflinePreBaking_HDR(const std::filesystem::path& hdrPath, const std::filesystem::path& warPath)
    {
        Pitaya::Import::Texture2DImportResult result;
        if (!Pitaya::Import::Import(Pitaya::Core::GUID(), hdrPath, true, false, result))
        {
            Pitaya::Log::Error("offline prebaking HDR fail, path:{}", hdrPath.string());
            return false; 
        }

        std::ofstream out(warPath, std::ios::binary);
        if (!out.is_open())
        {
            return false;
        }

        out.write(reinterpret_cast<const char*>(&result.GUID), sizeof(Pitaya::Core::GUID));
        out.write(reinterpret_cast<const char*>(&result.Width), sizeof(int));
        out.write(reinterpret_cast<const char*>(&result.Height), sizeof(int));
        out.write(reinterpret_cast<const char*>(&result.Channels), sizeof(int));

        out.write(reinterpret_cast<const char*>(&result.IsGenerateMipmap), sizeof(bool));
        out.write(reinterpret_cast<const char*>(&result.Usage), sizeof(Pitaya::Asset::TextureUsage));
        out.write(reinterpret_cast<const char*>(&result.isNearest), sizeof(bool));

        uint32_t dataByteSize = static_cast<uint32_t>(result.Data.size());
        out.write(reinterpret_cast<const char*>(&dataByteSize), sizeof(uint32_t)); 
        if (dataByteSize > 0) { out.write(reinterpret_cast<const char*>(result.Data.data()), dataByteSize * sizeof(uint8_t)); }

        out.close();
        return true;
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
            OfflinePreBaking_HDR(inputObjPath, outputPath);
        }
    }
}
