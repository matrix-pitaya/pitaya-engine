#pragma once

#include<Core/Camera/CameraState.h>
#include<Core/StateFlags/StateFlags.h>
#include<Asset/Common/AssetRef.h>
#include<Asset/Common/RenderTarget.h>
#include<Asset/Common/FuncTable.h>
#include<Render/Common/PostProcessSetting.h>
#include<Render/Common/RenderLayer.h>

namespace Pitaya::Runtime
{
	struct Camera
	{
	public:
		inline Pitaya::Core::CameraState GetCameraState() const noexcept
		{
			return cameraState;
		}
		inline Pitaya::Render::RenderLayer GetCullingMask() const noexcept
		{
			return cullingMask.GetEnum();
		}
		inline Pitaya::Render::PostProcessSetting& GetPostProcessSetting() noexcept
		{
			return postProcessSetting;
		}
		inline const Pitaya::Asset::AssetRef<Pitaya::Asset::RenderTarget>& GetRenderTarget() const noexcept
		{
			return renderTarget;
		}
		inline Pitaya::Asset::RenderTarget* GetNativeRenderTarget() noexcept
		{
			return renderTarget.GetNativeAssetData();
		}
		inline bool GetRenderTargetIsReady() const noexcept
		{
			const auto* target = renderTarget.Get();
			return target && target->HasFrameBuffers();
		}
		inline bool GetIsRenderToMainDisplayRT() const noexcept
		{
			return renderTarget == nullptr;
		}

	public:
		inline void SetCameraState(Pitaya::Core::CameraState state) noexcept
		{
			cameraState = state;
		}
		inline void SetCullingMask(Pitaya::Render::RenderLayer mask) noexcept
		{
			cullingMask = mask;
		}
		inline void SetRenderTarget(const Pitaya::Core::GUID& renderTargetGUID) noexcept
		{
			renderTarget = Pitaya::Asset::LoadAsset<Pitaya::Asset::RenderTarget>(renderTargetGUID);
		}

	public:
		inline void MarkRenderToMainDisplayRT() noexcept
		{
			renderTarget = nullptr;
		}

	private:
		Pitaya::Core::CameraState cameraState;
		Pitaya::Core::StateFlags<Pitaya::Render::RenderLayer> cullingMask = static_cast<Pitaya::Render::RenderLayer>(~static_cast<uint32_t>(Pitaya::Render::RenderLayer::EditorOnly));
		Pitaya::Asset::AssetRef<Pitaya::Asset::RenderTarget> renderTarget = nullptr;	// A null target renders to the main display.
		Pitaya::Render::PostProcessSetting postProcessSetting;		// TODO Generate PostProcessSetting from an asset.
	};
}
