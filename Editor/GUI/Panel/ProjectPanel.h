#pragma once

#include<Editor/GUI/Panel/Panel.h>
#include<Editor/GUI/Utils/AssetDragDrop.h>
#include<IO/Common/FileType.h>

#include<eastl/string.h>
#include<eastl/string_view.h>
#include<eastl/vector.h>
#include<filesystem>
#include<span>
#include<string>
#include<unordered_map>

namespace Pitaya::Editor
{
    class ProjectPanel : public Panel
    {
        friend class Pitaya::Editor::GUI;
    private:
        struct FileNode
        {
            std::filesystem::path path;
            std::string name;
            bool isDirectory = false;
            bool isScript = false;
            AssetDragDrop::Kind kind = AssetDragDrop::Kind::None;
        };
        struct DirectoryCache
        {
            eastl::vector<FileNode> nodes;
            std::filesystem::file_time_type lastWriteTime = {};
            double nextCheckTime = 0.0f;
        };

    private:
        explicit ProjectPanel(eastl::string_view name = "Project")
            : Panel(name) { }
        ~ProjectPanel() override = default;

    public:
        ProjectPanel(const ProjectPanel&) = delete;
        ProjectPanel& operator=(const ProjectPanel&) = delete;
        ProjectPanel(ProjectPanel&&) = delete;
        ProjectPanel& operator=(ProjectPanel&&) = delete;

    public:
        void ProcessFileChanges(std::span<const Pitaya::IO::FileChange> changes);

    private:
        void OnImGuiRender() override;
        void SetDirectory(const std::filesystem::path& directory);
        void DrawDirectoryTree(const FileNode& directory);
        void DrawDirectoryContents();
        const eastl::vector<FileNode>& GetCachedDirectoryNodes(const std::filesystem::path& directory);

    private:
        bool DrawProjectMenu();
        void InspectMaterial();
        void CreateMaterial();
        void Reimport();
        void DrawCreateScriptDialog(bool create);
        const char* CreateScript();

    private:
        FileNode assetRoot;
        AssetDragDrop::Kind selectedKind = AssetDragDrop::Kind::None;
        std::filesystem::path workspace;
        std::filesystem::path currentDirectory;
        std::filesystem::path selectedPath;
        std::filesystem::path scriptDirectory;
        std::string directoryLabel;
        std::string scriptDirectoryLabel;
        std::unordered_map<std::filesystem::path, DirectoryCache> directoryCache;
        eastl::string scriptName;
        const char* scriptError = nullptr;
        bool revealSelection = false;
    };
}
