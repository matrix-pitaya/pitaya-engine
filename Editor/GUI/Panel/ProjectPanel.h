#pragma once

#include<Editor/GUI/Panel/Panel.h>

#include<eastl/string.h>
#include<eastl/string_view.h>
#include<eastl/vector.h>
#include<filesystem>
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

    private:
        void OnImGuiRender() override;
        void SetDirectory(const std::filesystem::path& directory);
        void DrawDirectoryTree(const FileNode& directory);
        void DrawDirectoryContents();
        const eastl::vector<FileNode>& GetCachedDirectoryNodes(const std::filesystem::path& directory);

    private:
        bool DrawScriptMenu();
        void DrawCreateScriptDialog(bool create);
        const char* CreateScript();

    private:
        FileNode assetRoot;
        std::filesystem::path workspace;
        std::filesystem::path currentDirectory;
        std::filesystem::path selectedPath;
        std::filesystem::path scriptDirectory;
        std::string directoryLabel;
        std::string scriptDirectoryLabel;
        std::unordered_map<std::filesystem::path, DirectoryCache> directoryCache;
        eastl::string scriptName;
        const char* scriptError = nullptr;
        bool revealScript = false;
    };
}
