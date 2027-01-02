#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/Container/ThreadSafe/ThreadSafeQueue.h>
#include<Core/Identifier/GUID.h>
#include<Core/Utils/Path.h>
#include<Context/Common/Module.h>
#include<IO/Common/FuncTable.h>

#include<Asset/Common/AssetRef.h>
#include<Asset/Common/AssetRequest.h>
#include<Asset/Common/AssetState.h>
#include<Asset/Common/Material.h>
#include<Asset/Common/MaterialData.h>
#include<Asset/Common/Mesh.h>
#include<Asset/Common/RenderTarget.h>
#include<Asset/Common/SkyBox.h>
#include<Import/Common/ImportResult.h>
#include<Import/Common/TextureImportSettings.h>
#include<Render/Command/ResourceCommand.h>

#include<eastl/string_view.h>
#include<eastl/unordered_map.h>
#include<eastl/vector.h>

#include<algorithm>
#include<cctype>
#include<cstdint>
#include<cstdio>
#include<cwctype>
#include<filesystem>
#include<fstream>
#include<functional>
#include<mutex>
#include<queue>
#include<span>
#include<string>
#include<string_view>
#include<system_error>
#include<tuple>
#include<type_traits>
#include<utility>
#include<variant>

namespace Pitaya::Asset
{
    class AssetHub
    {
    public:
        struct Factory
        {
            friend class Pitaya::Engine::Module<AssetHub>;
        private:
            static AssetHub* Create()
            {
                return PITAYA_NEW(AssetHub);
            }
            static void Destroy(AssetHub* assetHub)
            {
                PITAYA_DELETE(assetHub);
            }
            static bool Initialize(AssetHub* assetHub)
            {
                return assetHub->Initialize();
            }
            static void Release(AssetHub* assetHub)
            {
                assetHub->Release();
            }
            static bool Startup(AssetHub* assetHub)
            {
                return assetHub->Startup();
            }
            static void Shutdown(AssetHub* assetHub)
            {
                assetHub->Shutdown();
            }
        };
        struct Callback
        {
            friend class Pitaya::Engine::Module<AssetHub>;
        private:
            static void OnCreateCompleted(AssetHub*) noexcept
            {

            }
            static void OnCreateFailed(AssetHub*) noexcept
            {

            }
            static void OnDestroyCompleted() noexcept
            {

            }
            static void OnDestroyFailed() noexcept
            {

            }
            static void OnInitializeCompleted(AssetHub*) noexcept
            {

            }
            static void OnInitializeFailed(AssetHub* assetHub) noexcept
            {
                assetHub->Release();
            }
            static void OnReleaseCompleted(AssetHub*) noexcept
            {

            }
            static void OnReleaseFailed(AssetHub*) noexcept
            {

            }
            static void OnStartupCompleted(AssetHub*) noexcept
            {

            }
            static void OnStartupFailed(AssetHub* assetHub) noexcept
            {
                assetHub->Shutdown();
            }
            static void OnShutdownCompleted(AssetHub*) noexcept
            {

            }
            static void OnShutdownFailed(AssetHub*) noexcept
            {

            }
        };

    private:
        struct Candidate
        {
            Pitaya::Core::GUID Id;
            uint64_t Revision;
            bool (AssetHub::* Collect)(const Candidate&);
        };
        struct MaterialSlot
        {
            Pitaya::Core::GUID Id;
            MaterialData Inline;
        };
        struct PendingMaterial
        {
            Pitaya::Core::GUID Id;
            uint64_t Revision;
            MaterialData Data;
        };
        struct LoadResult
        {
            Pitaya::Core::GUID Id;
            uint64_t Revision = 1;
            std::variant<std::monostate, Pitaya::Render::ResourceCommand, MaterialData, RenderTarget> Data;
            eastl::vector<MaterialSlot> Materials;
            eastl::vector<std::filesystem::path> Dependencies;
            bool NamedStages = false;
            std::string Error;
            void (AssetHub::* Publish)(LoadResult&&) = nullptr;
        };

    private:
        class AssetLoader
        {
        private:
            // Local, versioned CPU payloads only. Never persist registry handles, pointers or revisions.
            class ArtifactCodec
            {
            private:
                inline static constexpr uint32_t Magic = 0x41544950; // PITA
                inline static constexpr uint32_t Version = 3;   // Bump only when the stored layout or import semantics invalidate existing artifacts.
                inline static constexpr size_t MaxBytes = 512 * 1024 * 1024;

            private:
                template<bool Reading>
                class Archive
                {
                public:
                    bool Transfer(auto& command);

                private:
                    template<typename T>
                    bool Entry(auto& command, uint8_t tag, uint8_t expected, Pitaya::Render::ResourceType type);
                    template<typename T>
                    bool Block(T* data, size_t count);
                    bool Fields(auto&... fields);
                    bool Resize(auto& values, size_t limit, size_t itemBytes);
                    bool Array(auto& values, size_t limit = MaxBytes);
                    bool Identifiers(auto& ids, size_t limit);
                    bool Pixels(auto& values, int width, int height, size_t bytesPerPixel);
                    template<typename T>
                    bool Payload(auto& data);
                    bool Layout(auto& layout);
                    bool Materials(auto& materials);
                    bool Mesh(auto& data);

                public:
                    std::conditional_t<Reading, std::ifstream, Pitaya::IO::FileWriter> File;
                    size_t Remaining = MaxBytes;
                    uint64_t Checksum = 14695981039346656037ull;
                };

            public:
                static bool Read(const std::filesystem::path& file, Pitaya::Render::ResourceCommand& command);
                static bool Write(const std::filesystem::path& file, const Pitaya::Render::ResourceCommand& command);
            };
            class SourceFingerprint
            {
            public:
                // Only the inputs consumed by the importer belong here. Referenced texture
                // assets are loaded independently and have their own fingerprints.
                static uint64_t Compute(const std::filesystem::path& path, eastl::vector<std::filesystem::path>* dependencies = nullptr);
                static uint64_t ComputeShader(const std::string& descriptor, std::span<const std::filesystem::path> stages);
                static bool Affects(const std::filesystem::path& source, const std::filesystem::path& changed);

            private:
                static std::filesystem::path Key(const std::filesystem::path& path);
                static bool IsShader(eastl::string_view extension);
                static int Slot(const std::filesystem::path& file, bool cube);
                template<typename Visitor>
                static bool VisitFolder(const std::filesystem::path& source, bool cube, Visitor&& visit);
                template<typename Visitor>
                static bool VisitDependencies(const std::filesystem::path& source, Visitor&& visit);
                template<typename Visitor>
                static bool VisitMaterialLibraries(std::ifstream& file, Visitor&& visit);
                template<typename Visitor>
                static bool VisitBuffers(const std::filesystem::path& source, std::ifstream& file, bool binary, Visitor&& visit);

                void AddBytes(const void* data, size_t size);
                bool AddFile(const std::filesystem::path& path);

            private:
                uint64_t value = 14695981039346656037ull;
            };

        public:
            static bool Load(const std::filesystem::path& path, Pitaya::Render::ResourceCommand& command, LoadResult& result);
            static bool IsFolderDependency(const std::filesystem::path& source, const std::filesystem::path& changed);
            static bool IsTexture2D(const std::filesystem::path& path);

        private:
            static std::filesystem::path GetArtifactPath(const Pitaya::Core::GUID& id, Pitaya::Render::ResourceType type, uint64_t fingerprint);
            template<typename Visitor>
            static bool ScanFolder(const std::filesystem::path& path, Visitor&& visit);

        private:
            static bool Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, Pitaya::Import::Texture2DImportResult& out);
            static bool Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, Pitaya::Import::TextureCubemapImportResult& out);
            static bool LoadShader(const std::filesystem::path& path, Pitaya::Render::ResourceCommand& command, LoadResult& result);
            static bool Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, Pitaya::Import::SkyBoxImportResult& out);
            static bool Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path,  Pitaya::Import::StaticMeshImportResult& out);
            static bool Load(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, Pitaya::Import::SkinnedMeshImportResult& out);
            static bool LoadMesh(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, std::variant<Pitaya::Import::StaticMeshImportResult, Pitaya::Import::SkinnedMeshImportResult>& out);
            template<typename T>
            static bool LoadTypedMesh(const Pitaya::Core::GUID& guid, const std::filesystem::path& path, T& out);

        private:
            template<typename Payload>
            static bool DecodeFile(const std::filesystem::path& path, Pitaya::Render::ResourceCommand& command);
            static bool Decode(const std::filesystem::path& path, Pitaya::Render::ResourceCommand& command);
        };
        class AssetRegistry
        {
        private:
            struct Record
            {
                std::filesystem::path Virtual;
                std::filesystem::path Native;
            };

        public:
            inline bool Initialize()
            {
                paths.clear();
                guids.clear();
                const auto& project = Pitaya::IO::GetRoot(Pitaya::IO::Directory::Project);
                if (IsMissing(project))
                    return true;

                return Pitaya::IO::EnumerateDirectory(project, true, [&](const std::filesystem::directory_entry& entry)
                {
                    const auto& file = entry.path();
                    std::error_code error;
                    if (!entry.is_regular_file(error) || IsMetadata(file))
                        return true;
                    if (!IsAsset(file) && !Pitaya::IO::Exists(MetadataPath(file)))
                        return true;

                    std::filesystem::path path;
                    Pitaya::Core::GUID id;
                    if (!RegisterAssetFile(file, project, path, id, true))
                        std::fprintf(stderr, "Cannot register asset or conflicting metadata: %s\n",
                            reinterpret_cast<const char*>(file.generic_u8string().c_str()));
                    return true;
                }) == Pitaya::IO::FileResult::Success;
            }

        public:
            inline bool RegisterAssetFile(const std::filesystem::path& inputPath, const std::filesystem::path& basePath, std::filesystem::path& out_virtualpath, Pitaya::Core::GUID& out_guid)
            {
                return RegisterAssetFile(inputPath, basePath, out_virtualpath, out_guid, false);
            }
            inline bool GetAssetGUIDByPath(const std::filesystem::path& path, Pitaya::Core::GUID& out_guid) const
            {
                const auto key = Pitaya::Core::PathKey(path);
                std::scoped_lock lock(mutex);
                const auto it = guids.find(key);
                if (it == guids.end()) { return false; }
                out_guid = it->second;
                return true;
            }
            inline bool GetAssetPathByGUID(const Pitaya::Core::GUID& guid, std::filesystem::path& out_path, bool native = false) const
            {
                std::scoped_lock lock(mutex);
                const auto it = paths.find(guid);
                if (it == paths.end() || it->second.Virtual.empty()) { return false; }
                out_path = native ? it->second.Native : it->second.Virtual;
                return true;
            }
            inline bool VerifySource(const Pitaya::Core::GUID& id, const std::filesystem::path& file)
            {
                {
                    std::scoped_lock lock(mutex);
                    const auto it = paths.find(id);
                    if (it == paths.end() || it->second.Virtual.empty())
                        return false;
                    if (it->second.Native == file)
                        return true;
                }

                // A rename is only a hint. Require the matching sidecar before adopting the new path.
                std::filesystem::path path;
                Pitaya::Core::GUID moved;
                return ReadMetadata(MetadataPath(file), moved) && moved == id &&
                    RegisterAssetFile(file, file.parent_path(), path, moved) && moved == id;
            }
            inline Pitaya::Core::GUID ResolveMaterial(const std::filesystem::path& modelPath, const Pitaya::Import::MaterialSource& source, MaterialData& data)
            {
                const auto directory = modelPath.parent_path();
                std::filesystem::path path;
                Pitaya::Core::GUID id;

                // A material name is a single filename stem, never a path supplied by the model.
                if (IsMaterialName(source.Name))
                {
                    std::u8string filename(source.Name.begin(), source.Name.end());
                    filename += u8".mat";
                    if (RegisterAssetFile(filename, directory, path, id))
                        return id;
                }

                data = MaterialData{};
                data.BaseColorFactor = source.BaseColorFactor;
                data.EmissiveFactor = source.EmissiveFactor;
                data.MetallicFactor = source.MetallicFactor;
                data.RoughnessFactor = source.RoughnessFactor;
                for (size_t i = 0; i < source.Textures.size(); ++i)
                {
                    const auto& texture = source.Textures[i];
                    if (texture.empty() || texture.has_root_path())
                        continue;

                    // Keep the built-in fallback for missing files or paths outside the project.
                    if (RegisterAssetFile(texture, directory, path, id))
                        data.Textures[i] = id;
                }
                return {};
            }

        private:
            inline bool RegisterAssetFile(const std::filesystem::path& inputPath, const std::filesystem::path& basePath, std::filesystem::path& out_virtualpath, Pitaya::Core::GUID& out_guid, bool discovering)
            {
                out_guid = {};
                if (IsMetadata(inputPath) || !Pitaya::IO::TransformToVirtualPath(inputPath, basePath, out_virtualpath) ||
                    !out_virtualpath.generic_u8string().starts_with(u8"project:/"))
                    return false;

                const auto source = Pitaya::IO::ResolvePath(out_virtualpath);
                if (!Pitaya::IO::IsFile(source) || IsMetadata(source)) { return false; }
                const auto key = Pitaya::Core::PathKey(out_virtualpath);
                const auto metadata = MetadataPath(source);
                Pitaya::Core::GUID guid;
                if (IsMissing(metadata))
                {
                    if (!GetAssetGUIDByPath(out_virtualpath, guid))
                        guid = Pitaya::Core::GUID::New();
                    if (!guid) { return false; }
                    // Another registry may have published its record first.
                    if (!CreateMetadata(metadata, guid) && !ReadMetadata(metadata, guid)) { return false; }
                }
                else if (!ReadMetadata(metadata, guid)) { return false; }

                std::unique_lock lock(mutex);
                const auto existing = guids.find(key);
                if (existing != guids.end())
                {
                    if (existing->second != guid) { return false; }
                    out_guid = guid;
                    return true;
                }
                const auto owner = paths.find(guid);
                if (owner != paths.end())
                {
                    if (owner->second.Virtual.empty()) { return false; }
                    if (discovering)
                    {
                        // No authoritative owner on a cold scan. Quarantine the ID until the next scan.
                        guids.erase(Pitaya::Core::PathKey(owner->second.Virtual));
                        owner->second = {};
                        return false;
                    }
                    // A move carries the sidecar. A duplicate must never steal the original binding.
                    const auto previous = owner->second.Native;
                    lock.unlock();
                    if (!IsMissing(previous) || !IsMissing(MetadataPath(previous)))
                        return false;

                    lock.lock();
                    const auto current = paths.find(guid);
                    if (current == paths.end() || current->second.Native != previous || guids.find(key) != guids.end())
                        return false;
                    guids.erase(Pitaya::Core::PathKey(current->second.Virtual));
                }
                paths.insert_or_assign(guid, Record{ out_virtualpath, source });
                guids.emplace(key, guid);
                out_guid = guid;
                return true;
            }

        private:
            static inline bool IsMaterialName(std::string_view name) noexcept
            {
                if (name.empty() || name.back() == '.' || name.back() == ' ' ||
                    name.find_first_of("/\\:*?\"<>|") != std::string_view::npos)
                    return false;

                for (const unsigned char c : name)
                    if (c < 32)
                        return false;

                return true;
            }
            static inline bool IsMetadata(const std::filesystem::path& file)
            {
                return Pitaya::Core::PathKey(file.extension()) == ".meta" || Pitaya::Core::PathKey(file.filename()) == ".meta";
            }
            static inline bool IsAsset(const std::filesystem::path& file)
            {
                const auto extension = Pitaya::Core::PathKey(file.extension());
                return AssetLoader::IsTexture2D(file) ||
                    extension == ".cubemap" || extension == ".shader" || extension == ".vert" ||
                    extension == ".frag" || extension == ".geom" || extension == ".obj" || extension == ".fbx" ||
                    extension == ".gltf" || extension == ".glb" || extension == ".dae" || extension == ".mat" || extension == ".rt";
            }
            static inline bool IsMissing(const std::filesystem::path& path)
            {
                std::error_code error;
                return std::filesystem::symlink_status(path, error).type() == std::filesystem::file_type::not_found;
            }

        public:
            static inline std::filesystem::path MetadataPath(std::filesystem::path path)
            {
                path += ".meta";
                return path;
            }
            static inline bool ReadMetadata(const std::filesystem::path& path, Pitaya::Core::GUID& id, Pitaya::Serialize::Serializable* settings = nullptr)
            {
                std::error_code error;
                if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(path, error))) { return false; }
                std::ifstream file;
                if (Pitaya::IO::OpenRead(path, file) != Pitaya::IO::FileResult::Success) { return false; }
                char buffer[1024];
                file.read(buffer, sizeof(buffer));
                if (!file.eof() || file.bad()) { return false; }
                std::string_view text(buffer, static_cast<size_t>(file.gcount()));
                constexpr std::string_view windowsHeader = "PitayaAsset 1\r\nGUID: ";
                if (text.starts_with(MetadataHeader)) { text.remove_prefix(MetadataHeader.size()); }
                else if (text.starts_with(windowsHeader)) { text.remove_prefix(windowsHeader.size()); }
                else { return false; }
                const auto end = text.find('\n');
                auto guid = text.substr(0, end);
                if (guid.ends_with('\r')) { guid.remove_suffix(1); }
                if (guid.size() != 36) { return false; }
                for (size_t i = 0; i < guid.size(); ++i)
                {
                    const bool separator = i == 8 || i == 13 || i == 18 || i == 23;
                    if (separator ? guid[i] != '-' : !std::isxdigit(static_cast<unsigned char>(guid[i]))) { return false; }
                }
                // Generated project UUIDs use the RFC variant. Built-ins occupy a different range.
                id = Pitaya::Core::GUID(guid);
                if ((id[1] & 0xc0) != 0x80) { return false; }

                // Legacy records contain only the header and GUID.
                if (end == text.npos || end + 1 == text.size()) { return true; }
                text.remove_prefix(end + 1);
                // Discovery reads the identity only. Importers parse their own settings on a cache miss.
                if (settings)
                    return settings->DeserializeFromString(std::string(text));
                return AssetLoader::IsTexture2D(path.stem()) && text.starts_with("Texture:");
            }

        private:
            static inline bool CreateMetadata(const std::filesystem::path& path, const Pitaya::Core::GUID& id)
            {
                const auto guid = id.ToString<std::string_view>();
                std::string text;
                text.reserve(MetadataHeader.size() + guid.size() + 1);
                text.append(MetadataHeader).append(guid).push_back('\n');
                if (AssetLoader::IsTexture2D(path.stem()))
                {
                    std::string settings;
                    if (!Pitaya::Import::TextureImportSettings{}.SerializeToString(settings)) { return false; }
                    text += settings;
                    text += '\n';
                }
                return Pitaya::IO::WriteText(path, text, Pitaya::IO::FileWriteMode::CreateNew) == Pitaya::IO::FileResult::Success;
            }

        private:
            inline static constexpr std::string_view MetadataHeader = "PitayaAsset 1\nGUID: ";

        private:
            mutable std::mutex mutex;
            eastl::unordered_map<Pitaya::Core::GUID, Record> paths;
            eastl::unordered_map<std::filesystem::path, Pitaya::Core::GUID, std::hash<std::filesystem::path>> guids;
        };
        class AssetCache
        {
        private:
            template<AssetType T>
            struct Pool
            {
                eastl::unordered_map<Pitaya::Core::GUID, Pitaya::Asset::AssetEntry<T>*> Assets;
                eastl::unordered_map<Pitaya::Core::GUID, Pitaya::Render::ResourceHandles> Handles;

                template<typename Func>
                inline void ForEach(Func& fn)
                {
                    for (const auto& [id, entry] : Assets)
                        fn(entry);
                }
            };

        public:
            template<AssetType T>
            inline auto& Entries()
            {
                return std::get<Pool<T>>(entries).Assets;
            }
            template<AssetType T>
            inline Pitaya::Asset::AssetEntry<T>* Find(const Pitaya::Core::GUID& id) const
            {
                const auto& assets = std::get<Pool<T>>(entries).Assets;
                auto it = assets.find(id);
                return it == assets.end() ? nullptr : it->second;
            }
            template<AssetType T>
            inline Pitaya::Asset::AssetEntry<T>* Insert(const Pitaya::Core::GUID& id, bool builtIn = false)
            {
                if (!id || Find<T>(id)) { return nullptr; }
                auto* entry = Pitaya::Core::New<Pitaya::Asset::AssetEntry<T>>();
                try
                {
                    entry->GUID = id;
                    entry->BuiltIn = builtIn;
                    Restart(entry);
                    Entries<T>().emplace(id, entry);
                    return entry;
                }
                catch (...)
                {
                    entry->Detach();
                    throw;
                }
            }
            template<AssetType T>
            inline void Restart(Pitaya::Asset::AssetEntry<T>* entry)
            {
                auto* pending = Pitaya::Core::New<T>();
                Pitaya::Core::Delete(std::exchange(entry->Pending, pending));
                entry->State = Pitaya::Asset::AssetStatus::Loading;
                if (entry->RenderState == Pitaya::Asset::RenderResourceState::Pending ||
                    entry->RenderState == Pitaya::Asset::RenderResourceState::Failed)
                    entry->RenderState = entry->Data ? Pitaya::Asset::RenderResourceState::Resident : Pitaya::Asset::RenderResourceState::Uninitialized;
                entry->Revision = ++revision;
                entry->UnusedSince = 0;
            }
            template<AssetType T>
            inline void SetHandles(const Pitaya::Core::GUID& id, const Pitaya::Render::ResourceHandles& handles)
            {
                if (Find<T>(id))
                    std::get<Pool<T>>(entries).Handles.emplace(id, handles);
            }
            template<AssetType T>
            inline bool TakeHandles(const Pitaya::Core::GUID& id, Pitaya::Render::ResourceHandles& out)
            {
                auto& handles = std::get<Pool<T>>(entries).Handles;
                auto it = handles.find(id);
                if (it == handles.end()) { return false; }
                out = it->second;
                handles.erase(it);
                return true;
            }
            template<AssetType T>
            inline bool Erase(const Pitaya::Core::GUID& id)
            {
                auto& pool = std::get<Pool<T>>(entries);
                auto it = pool.Assets.find(id);
                if (it == pool.Assets.end() || it->second->RefCount.HasRef() || pool.Handles.contains(id))
                    return false;

                auto* entry = it->second;
                pool.Assets.erase(it);
                entry->Detach();
                return true;
            }
            template<typename Func>
            inline void ForEach(Func&& fn)
            {
                std::apply([&](auto&... pools) { (pools.ForEach(fn), ...); }, entries);
            }
            inline void Clear()
            {
                ForEach([](auto* entry)
                {
                    entry->Detach();
                });
                std::apply([](auto&... pools) { ((pools.Assets.clear(), pools.Handles.clear()), ...); }, entries);
            }

        private:
            // Destroy asset owners before the dependencies referenced by their data.
            std::tuple<Pool<Mesh>, Pool<Material>, Pool<Shader>, Pool<Texture>, Pool<SkyBox>, Pool<RenderTarget>> entries;
            uint64_t revision = 0;
        };
        class AssetRequests
        {
        private:
            struct Item
            {
                Pitaya::Asset::AssetRequest Request;
                std::function<Pitaya::Asset::AssetStatus()> Status;
            };

        public:
            inline void Track(Pitaya::Asset::AssetRequest request, std::function<Pitaya::Asset::AssetStatus()> status)
            {
                pending.push_back({ std::move(request), std::move(status) });
            }
            inline void Dispatch()
            {
                if (dispatching || pending.empty()) { return; }

                // Keep this batch stable while callbacks enqueue requests for the next frame.
                batch.swap(pending);
                pending.reserve(batch.size());
                dispatching = true;
                for (auto& item : batch)
                {
                    const auto state = GetResult(item);
                    if (state == Pitaya::Asset::RequestState::Pending)
                    {
                        pending.push_back(std::move(item));
                        continue;
                    }

                    try
                    {
                        item.Request.Settle(state);
                    }
                    catch (...)
                    {
                        std::fputs("Asset request callback failed.\n", stderr);
                    }
                }
                batch.clear();
                dispatching = false;
            }
            inline void Clear() noexcept
            {
                for (auto& item : pending)
                    item.Request.Abandon();

                for (auto& item : batch)
                    item.Request.Abandon();

                pending.clear();
                if (!dispatching) { batch.clear(); }
            }

        private:
            static inline Pitaya::Asset::RequestState GetResult(const Item& item) noexcept
            {
                const auto state = item.Request.GetState();
                if (state != Pitaya::Asset::RequestState::Pending) { return state; }
                try
                {
                    switch (item.Status())
                    {
                        case Pitaya::Asset::AssetStatus::Loading: return Pitaya::Asset::RequestState::Pending;
                        case Pitaya::Asset::AssetStatus::Loaded: return Pitaya::Asset::RequestState::Completed;
                        case Pitaya::Asset::AssetStatus::Unloading: return Pitaya::Asset::RequestState::Cancelled;
                        default: return Pitaya::Asset::RequestState::Failed;
                    }
                }
                catch (...)
                {
                    return Pitaya::Asset::RequestState::Failed;
                }
            }

        private:
            eastl::vector<Item> pending;
            eastl::vector<Item> batch;
            bool dispatching = false;
        };

    private:
        // The main thread indexes the filesystem inputs discovered by import jobs.
        // Assets referenced by GUID use AssetRef and follow a new publication directly.
        class AssetSourceIndex
        {
        private:
            struct Source
            {
                std::filesystem::path Path;
                bool NamedStages = false;
            };

        public:
            inline void Track(const Pitaya::Core::GUID& id, const std::filesystem::path& file)
            {
                sources[id] = { Pitaya::Core::PathKey(file) };
            }
            inline void UpdateDependencies(const Pitaya::Core::GUID& id, eastl::vector<std::filesystem::path>&& files, bool replace, bool namedStages = false)
            {
                sources[id].NamedStages = namedStages;
                if (replace)
                    RemoveDependencies(id);
                if (files.empty())
                    return;

                const auto existing = inputs.find(id);
                for (auto& path : files)
                {
                    path = Pitaya::Core::PathKey(path);
                    auto& ids = dependents[path];
                    if (std::find(ids.begin(), ids.end(), id) != ids.end())
                        continue;
                    ids.push_back(id);
                    if (existing != inputs.end())
                        existing->second.push_back(std::move(path));
                }
                if (existing == inputs.end())
                    inputs.emplace(id, std::move(files));
            }
            inline void Remove(const Pitaya::Core::GUID& id)
            {
                RemoveDependencies(id);
                sources.erase(id);
            }
            inline void CollectAll(eastl::unordered_map<Pitaya::Core::GUID, std::filesystem::path>& affected) const
            {
                for (const auto& [id, source] : sources)
                    affected.try_emplace(id);
            }

        public:
            void FindDependents(const std::filesystem::path& file, eastl::unordered_map<Pitaya::Core::GUID, std::filesystem::path>& affected, const std::filesystem::path& renamed = {}) const;

        private:
            inline void RemoveDependencies(const Pitaya::Core::GUID& id)
            {
                auto it = inputs.find(id);
                if (it == inputs.end())
                    return;

                for (const auto& path : it->second)
                {
                    auto found = dependents.find(path);
                    if (found == dependents.end())
                        continue;

                    auto& ids = found->second;
                    ids.erase(std::remove(ids.begin(), ids.end(), id), ids.end());
                    if (ids.empty())
                        dependents.erase(found);
                }
                inputs.erase(it);
            }

        private:
            eastl::unordered_map<Pitaya::Core::GUID, Source> sources;
            eastl::unordered_map<Pitaya::Core::GUID, eastl::vector<std::filesystem::path>> inputs;
            eastl::unordered_map<std::filesystem::path, eastl::vector<Pitaya::Core::GUID>, std::hash<std::filesystem::path>> dependents;
        };

    private:
        AssetHub() = default;
        ~AssetHub() = default;

    public:
        AssetHub(const AssetHub&) = delete;
        AssetHub& operator=(const AssetHub&) = delete;
        AssetHub(AssetHub&&) = delete;
        AssetHub& operator=(AssetHub&&) = delete;

    private:
        bool Initialize();
        void Release();
        bool Startup();
        void Shutdown() noexcept;

    public:
        void Synchronize(Pitaya::Core::PassKey<Pitaya::Engine::Engine>);
        void ProcessFileChanges(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, std::span<const Pitaya::IO::FileChange> changes);

    private:
        void InitializeBuiltIns();
        void PrepareMaterial(Pitaya::Asset::AssetEntry<Material>* entry, MaterialData data);
        void ResolveMaterials();
        bool ReloadSources(const eastl::unordered_map<Pitaya::Core::GUID, std::filesystem::path>& affected);
        bool ReloadSource(const Pitaya::Core::GUID& id, const std::filesystem::path& file);
        Pitaya::Asset::AssetRef<Material> CreateInlineMaterial(const MaterialData& data);

    public:
        inline void Track(Pitaya::Asset::AssetRequest request, std::function<Pitaya::Asset::AssetStatus()> status)
        {
            if (!acceptingRequests)
            {
                request.Abandon();
                return;
            }
            requests.Track(std::move(request), std::move(status));
        }

    public:
        template<AssetType T>
        inline Pitaya::Asset::AssetRef<T> LoadAsset(const Pitaya::Core::GUID& id)
        {
            if (!acceptingRequests || !id) { return nullptr; }
            if (auto* entry = cache.Find<T>(id))
                return Pitaya::Asset::AssetRef<T>(entry);

            std::filesystem::path path;
            if (!registry.GetAssetPathByGUID(id, path, true))
                return nullptr;

            auto* entry = cache.Insert<T>(id);
            if (!entry)
                return Pitaya::Asset::AssetRef<T>(cache.Find<T>(id));

            ScheduleCollection(entry);
            LoadSource<T>(id, path);
            return Pitaya::Asset::AssetRef<T>(entry);
        }
        template<AssetType T>
        inline const T* FindBuiltIn(const Pitaya::Core::GUID& id) const noexcept
        {
            const auto* entry = cache.Find<T>(id);
            return entry && entry->BuiltIn ? entry->Data : nullptr;
        }
        template<AssetType T>
        inline bool UnloadAsset(Pitaya::Core::GUID id)
        {
            auto* entry = cache.Find<T>(id);
            if (!entry || entry->BuiltIn || entry->RefCount.HasRef()) { return false; }
            Retire(entry);
            if (!cache.Erase<T>(id))
                return false;
            if (!cache.Find<Texture>(id) && !cache.Find<Shader>(id) && !cache.Find<Mesh>(id) &&
                !cache.Find<Material>(id) && !cache.Find<RenderTarget>(id) && !cache.Find<SkyBox>(id))
                sourceIndex.Remove(id);
            return true;
        }
        inline bool RegisterAssetFile(const std::filesystem::path& path, const std::filesystem::path& base, std::filesystem::path& result, Pitaya::Core::GUID& id)
        {
            return registry.RegisterAssetFile(path, base, result, id);
        }
        inline bool GetAssetPathByGUID(const Pitaya::Core::GUID& id, std::filesystem::path& path) const
        {
            return registry.GetAssetPathByGUID(id, path);
        }
        inline bool GetAssetGUIDByPath(const std::filesystem::path& path, Pitaya::Core::GUID& id) const
        {
            return registry.GetAssetGUIDByPath(path, id);
        }

    public:
        bool ReloadAsset(const Pitaya::Core::GUID& id);

    private:
        template<AssetType T>
        static constexpr Pitaya::Render::ResourceType GetResourceType()
        {
            if constexpr (std::is_same_v<T, Texture>) { return Pitaya::Render::ResourceType::Texture; }
            if constexpr (std::is_same_v<T, Shader>) { return Pitaya::Render::ResourceType::Shader; }
            if constexpr (std::is_same_v<T, Mesh>) { return Pitaya::Render::ResourceType::Mesh; }
            if constexpr (std::is_same_v<T, RenderTarget>) { return Pitaya::Render::ResourceType::RenderTarget; }
            if constexpr (std::is_same_v<T, SkyBox>) { return Pitaya::Render::ResourceType::SkyBox; }
            return Pitaya::Render::ResourceType::Invalid;
        }
        inline void Retire(Pitaya::Asset::AssetEntry<Material>* entry)
        {
            if (entry->Data)
                retiredMaterials.push_back(entry->Data->SortId);
        }
        template<AssetType T>
        inline void Retire(Pitaya::Asset::AssetEntry<T>* entry)
        {
            Pitaya::Render::ResourceHandles handles;
            if (cache.TakeHandles<T>(entry->GUID, handles))
                commands.push_back({ handles, entry->GUID, entry->Revision, GetResourceType<T>() });
        }
        template<AssetType T>
        inline void ScheduleCollection(Pitaya::Asset::AssetEntry<T>* entry)
        {
            candidates.push_back({ entry->GUID, entry->Revision, &AssetHub::Collect<T> });
        }
        template<AssetType T>
        inline bool Collect(const Candidate& candidate)
        {
            auto* entry = cache.Find<T>(candidate.Id);
            if (!entry || entry->Revision != candidate.Revision)
                return true;
            if (entry->RefCount.HasRef())
                entry->UnusedSince = 0;
            else if (!entry->UnusedSince)
                entry->UnusedSince = frame;
            else if (frame - entry->UnusedSince >= UnusedFrameLimit)
                return UnloadAsset<T>(candidate.Id);
            return false;
        }

    private:
        void CollectUnused();

    private:
        template<AssetType T>
        void Integrate(LoadResult&& result);
        template<AssetType T>
        void LoadSource(const Pitaya::Core::GUID& id, const std::filesystem::path& path);

    private:
        template<AssetType T>
        void Prepare(Pitaya::Asset::AssetEntry<T>* entry, Pitaya::Render::ResourceCommand&& command);
        template<AssetType T>
        void Publish(const Pitaya::Render::ResourceResult& result);

    public:
        inline auto& AccessResourceCommands(Pitaya::Core::PassKey<Pitaya::Engine::Engine>) noexcept
        {
            return commands;
        }
        inline auto& AccessRetiredMaterials(Pitaya::Core::PassKey<Pitaya::Engine::Engine>) noexcept
        {
            return retiredMaterials;
        }
        inline auto& AccessResourceResults(Pitaya::Core::PassKey<Pitaya::Engine::Engine>) noexcept
        {
            return results;
        }

    private:
        inline static constexpr uint64_t UnusedFrameLimit = 120;

    private:
        bool acceptingRequests = false;
        uint64_t frame = 0;
        size_t cursor = 0;

        std::queue<LoadResult> pending;
        std::queue<Pitaya::Render::ResourceResult> results;
        eastl::vector<uint32_t> retiredMaterials;
        eastl::vector<Candidate> candidates;
        eastl::vector<Pitaya::Render::ResourceCommand> commands;
        eastl::vector<PendingMaterial> waitingMaterials;
        Pitaya::Core::ThreadSafeQueue<LoadResult> completed;
        
        AssetCache cache;
        AssetRegistry registry;
        AssetRequests requests;
        AssetSourceIndex sourceIndex;
    };
}
