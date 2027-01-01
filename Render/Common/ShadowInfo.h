#pragma once

#include<Core/Layout/def.h>

#include<glm.hpp>
#include<cstdint>

namespace Pitaya::Render
{
	inline constexpr const uint32_t CSM_CASCADE_COUNT = 4;
	inline constexpr const uint32_t POINT_SHADOW_FACE_COUNT = 6;

	// Per-frame shadow metadata on the CPU
	struct ShadowCasterSlice
	{
		uint32_t LightType;      // 0=Dir, 1=Point, 2=Spot
		uint32_t LightIndex;     // Index into Lights.
		uint32_t PassIndex;      // Render pass index for cascades. Point lights and spotlights use UINT32_MAX.
		uint32_t MatrixOffset;   // First matrix in ShadowMatrices.
		uint32_t MatrixCount;    // 4 / 6 / 1
		uint32_t LayerOffset;    // First layer in the shadow texture array.
		float NearPlane;
		float FarPlane;
	};

	// Shadow data uploaded to the GPU through the SSBO
	// [SSBO layout]
	// ShadowSSBOHeader                                    (4 × uint + 4 × uint padding → 32 bytes)
	// CascadeSplitInfo[dirLightCount × passCount]         (16 bytes each)
	// ShadowSliceGPU[totalSliceCount]                     (16 bytes each)
	// mat4 ShadowMatrices[totalMatrixCount]               (64 bytes each)

	struct STD140_LAYOUT ShadowSliceGPU
	{
		uint32_t MatrixOffset;		// First matrix in ShadowMatrices.
		uint32_t LayerOffset;		// First layer in the shadow texture array.
		uint32_t LightType;			// 0=Dir, 1=Point, 2=Spot
		uint32_t _pad0;
	};

	struct STD140_LAYOUT ShadowSSBOHeader
	{
		uint32_t DirectionalLightCount;
		uint32_t SpotLightCount;
		uint32_t PointLightCount;
		uint32_t TotalMatrixCount;
		uint32_t CascadeSplitCount;
		uint32_t ShadowSliceCount;
		uint32_t _pad0;
		uint32_t _pad1;
	};

	struct CascadeSplitInfo
	{
		glm::vec4 Distances;  // View-space far plane distances for cascades 0 through 3.
	};
}