#pragma once

#include<Core/PassKey/PassKey.h>
#include<Core/Identifier/GUID.h>
#include<Context/Context.h>
#include<Asset/Common/AssetRef.h>
#include<Asset/Common/AssetRequest.h>
#include<Asset/Common/AssetType.h>
#include<type_traits>
#include<stdexcept>
#include<string>
#include<filesystem>

namespace Pitaya::Engine
{
	template<>
	struct FuncTable<Pitaya::Asset::AssetHub>
	{
		friend class Pitaya::Engine::Engine;

	private:
		FuncTable() = default;
		~FuncTable() = default;

	public:
		FuncTable(const FuncTable&) = delete;
		FuncTable& operator=(const FuncTable&) = delete;
		FuncTable(FuncTable&&) = delete;
		FuncTable& operator=(FuncTable&&) = delete;

	public:
		inline bool Verify() const
		{
			if (!OnLoadTexture) { throw std::runtime_error("FuncTable miss [Asset::OnLoadTexture] Function!"); }
			if (!OnLoadShader) { throw std::runtime_error("FuncTable miss [Asset::OnLoadShader] Function!"); }
			if (!OnLoadMesh) { throw std::runtime_error("FuncTable miss [Asset::OnLoadMesh] Function!"); }
			if (!OnLoadMaterial) { throw std::runtime_error("FuncTable miss [Asset::OnLoadMaterial] Function!"); }
			if (!OnLoadRenderTarget) { throw std::runtime_error("FuncTable miss [Asset::OnLoadRenderTarget] Function!"); }
			if (!OnLoadSkyBox) { throw std::runtime_error("FuncTable miss [Asset::OnLoadSkyBox] Function!"); }
			if (!OnGetAssetPathByGUID) { throw std::runtime_error("FuncTable miss [Asset::GetAssetPathByGUID] Function!"); }
			if (!OnGetAssetGUIDByPath) { throw std::runtime_error("FuncTable miss [Asset::GetAssetGUIDByPath] Function!"); }
			if (!OnRegisterAssetFile) { throw std::runtime_error("FuncTable miss [Asset::RegisterAssetFile] Function!"); }
			if (!OnReloadAsset) { throw std::runtime_error("Missing asset reload function."); }
			if (!OnTrackRequest) { throw std::runtime_error("Missing asset request tracker."); }
			return true;
		}
		inline void Nullify() noexcept
		{
			OnLoadTexture = nullptr;
			OnLoadShader = nullptr;
			OnLoadMesh = nullptr;
			OnLoadMaterial = nullptr;
			OnLoadRenderTarget = nullptr;
			OnLoadSkyBox = nullptr;
			OnGetAssetPathByGUID = nullptr;
			OnGetAssetGUIDByPath = nullptr;
			OnRegisterAssetFile = nullptr;
			OnReloadAsset = nullptr;
			OnTrackRequest = nullptr;
		}

	public:
		inline Pitaya::Asset::AssetRef<Pitaya::Asset::Texture> InvokeOnLoadTexture(Pitaya::Core::GUID guid)
		{
			return OnLoadTexture(guid);
		}
		inline Pitaya::Asset::AssetRef<Pitaya::Asset::Shader> InvokeOnLoadShader(Pitaya::Core::GUID guid)
		{
			return OnLoadShader(guid);
		}
		inline Pitaya::Asset::AssetRef<Pitaya::Asset::Mesh> InvokeOnLoadMesh(Pitaya::Core::GUID guid)
		{
			return OnLoadMesh(guid);
		}
		inline Pitaya::Asset::AssetRef<Pitaya::Asset::Material> InvokeOnLoadMaterial(Pitaya::Core::GUID guid)
		{
			return OnLoadMaterial(guid);
		}
		inline Pitaya::Asset::AssetRef<Pitaya::Asset::RenderTarget> InvokeOnLoadRenderTarget(Pitaya::Core::GUID guid)
		{
			return OnLoadRenderTarget(guid);
		}
		inline Pitaya::Asset::AssetRef<Pitaya::Asset::SkyBox> InvokeOnLoadSkyBox(Pitaya::Core::GUID guid)
		{
			return OnLoadSkyBox(guid);
		}
		inline bool InvokeOnGetAssetPathByGUID(Pitaya::Core::GUID guid, std::filesystem::path& out_path)
		{
			return OnGetAssetPathByGUID(guid, out_path);
		}
		inline bool InvokeOnGetAssetGUIDByPath(const std::filesystem::path& path, Pitaya::Core::GUID& out_guid)
		{
			return OnGetAssetGUIDByPath(path, out_guid);
		}
		inline bool InvokeOnRegisterAssetFile(const std::filesystem::path& inputPath, const std::filesystem::path& basePath, std::filesystem::path& out_virtualpath, Pitaya::Core::GUID& out_guid)
		{
			return OnRegisterAssetFile(inputPath, basePath, out_virtualpath, out_guid);
		}
        inline bool InvokeOnReloadAsset(Pitaya::Core::GUID id)
        {
            return OnReloadAsset(id);
        }
        inline void InvokeOnTrackRequest(Pitaya::Asset::AssetRequest request, std::function<Pitaya::Asset::AssetStatus()> status)
        {
            OnTrackRequest(std::move(request), std::move(status));
        }
	private:
		bool (ENGINE_CALL *OnReloadAsset)(Pitaya::Core::GUID) = nullptr;
		Pitaya::Asset::AssetRef<Pitaya::Asset::Texture>(ENGINE_CALL *OnLoadTexture)(Pitaya::Core::GUID) = nullptr;
		Pitaya::Asset::AssetRef<Pitaya::Asset::Shader>(ENGINE_CALL *OnLoadShader)(Pitaya::Core::GUID) = nullptr;
		Pitaya::Asset::AssetRef<Pitaya::Asset::Mesh>(ENGINE_CALL *OnLoadMesh)(Pitaya::Core::GUID) = nullptr;
		Pitaya::Asset::AssetRef<Pitaya::Asset::Material>(ENGINE_CALL *OnLoadMaterial)(Pitaya::Core::GUID) = nullptr;
		Pitaya::Asset::AssetRef<Pitaya::Asset::RenderTarget>(ENGINE_CALL *OnLoadRenderTarget)(Pitaya::Core::GUID) = nullptr;
		Pitaya::Asset::AssetRef<Pitaya::Asset::SkyBox>(ENGINE_CALL *OnLoadSkyBox)(Pitaya::Core::GUID) = nullptr;
		bool (ENGINE_CALL *OnGetAssetPathByGUID)(Pitaya::Core::GUID, std::filesystem::path&) = nullptr;
		bool (ENGINE_CALL *OnGetAssetGUIDByPath)(const std::filesystem::path&, Pitaya::Core::GUID&) = nullptr;
		bool (ENGINE_CALL *OnRegisterAssetFile)(const std::filesystem::path&, const std::filesystem::path&, std::filesystem::path&, Pitaya::Core::GUID&) = nullptr;
        void (ENGINE_CALL *OnTrackRequest)(Pitaya::Asset::AssetRequest, std::function<Pitaya::Asset::AssetStatus()>) = nullptr;
	};
}

namespace Pitaya::Asset
{
	template<AssetType T>
	inline Pitaya::Asset::AssetRef<T> LoadAsset(Pitaya::Core::GUID guid)
	{
		if constexpr (std::is_same_v<T, Pitaya::Asset::Texture>) { return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Asset::AssetHub>().InvokeOnLoadTexture(guid); }
		if constexpr (std::is_same_v<T, Pitaya::Asset::Shader>) { return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Asset::AssetHub>().InvokeOnLoadShader(guid); }
		if constexpr (std::is_same_v<T, Pitaya::Asset::Mesh>) { return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Asset::AssetHub>().InvokeOnLoadMesh(guid); }
		if constexpr (std::is_same_v<T, Pitaya::Asset::Material>) { return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Asset::AssetHub>().InvokeOnLoadMaterial(guid); }
		if constexpr (std::is_same_v<T, Pitaya::Asset::RenderTarget>) { return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Asset::AssetHub>().InvokeOnLoadRenderTarget(guid); }
		if constexpr (std::is_same_v<T, Pitaya::Asset::SkyBox>) { return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Asset::AssetHub>().InvokeOnLoadSkyBox(guid); }
	}
    inline bool ReloadAsset(Pitaya::Core::GUID id)
    {
        return Pitaya::Engine::Context::Instance().GetFuncTable<AssetHub>().InvokeOnReloadAsset(id);
    }
    // Main-thread API. Even a cache hit is delivered at the next synchronization.
    template<AssetType T, typename Callback>
    inline Pitaya::Asset::AssetRequest RequestAsset(Pitaya::Core::GUID guid, Callback&& callback)
    {
        auto asset = LoadAsset<T>(guid);
        Pitaya::Asset::AssetRequest request(
            [asset, notify = std::forward<Callback>(callback)](Pitaya::Asset::RequestState state) mutable
            {
                notify(state, asset);
            });
        Pitaya::Engine::Context::Instance().GetFuncTable<AssetHub>().InvokeOnTrackRequest(request, [asset] { return asset.GetState(); });
        return request;
    }
	inline bool GetAssetPathByGUID(Pitaya::Core::GUID guid, std::filesystem::path& out_path)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Asset::AssetHub>().InvokeOnGetAssetPathByGUID(guid, out_path);
	}
	inline bool GetAssetGUIDByPath(const std::filesystem::path& path, Pitaya::Core::GUID& out_guid)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Asset::AssetHub>().InvokeOnGetAssetGUIDByPath(path, out_guid);
	}
	inline bool RegisterAssetFile(const std::filesystem::path& inputPath, const std::filesystem::path& basePath, std::filesystem::path& out_virtualpath, Pitaya::Core::GUID& out_guid)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Asset::AssetHub>().InvokeOnRegisterAssetFile(inputPath, basePath, out_virtualpath, out_guid);
	}
}
