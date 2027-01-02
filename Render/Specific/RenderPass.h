#pragma once

#include<Core/StateFlags/StateFlags.h>
#include<Core/Camera/CameraSnapshot.h>
#include<Render/Common/RenderLayer.h>
#include<Asset/Common/AssetType.h>

namespace Pitaya::Render
{
	struct RenderPass
	{
		Pitaya::Core::CameraSnapshot CameraSnapshot;
		Pitaya::Core::StateFlags<Pitaya::Render::RenderLayer> CullingMask;
		Pitaya::Asset::RenderTarget* RenderTarget = nullptr;
		float NearClip = 0.1f;
		float FarClip = 100.0f;
		uint32_t PostProcessOffset = 0;
		uint32_t PostProcessCount = 0;
		uint32_t LightCount = 0;
	};
}