#pragma once

#include<cstdint>

namespace Pitaya::Graphic
{
	enum class UBOBindPoint : uint32_t
	{
		CameraSnapshot = 0,
		PostProcessUBO = 1,
		SceneInfo = 2
	};

	enum class SSBOBindPoint : uint32_t
	{
		InstanceModelTransform = 0,
		BoneInverseMatrice = 1,
		SceneLights = 2,
		Shadow = 3,
		Material = 4
	};
}
