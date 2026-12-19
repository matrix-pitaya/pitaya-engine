#pragma once

#include<Render/Common/ShadowInfo.h>
#include<eastl/vector.h>

namespace Pitaya::Render
{
	struct LightShadowSetup
	{
		const eastl::vector<ShadowCasterSlice>& Slices;
		const eastl::vector<glm::mat4>& Matrices;
		const eastl::vector<CascadeSplitInfo>& CascadeSplits;
		uint32_t DirCount = 0;
		uint32_t SpotCount = 0;
		uint32_t PointCount = 0;
	};
}
