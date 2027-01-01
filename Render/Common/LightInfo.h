#pragma once

#include<Core/Layout/def.h>
#include<glm.hpp>

namespace Pitaya::Render
{
	struct STD140_LAYOUT LightInfo
	{
		glm::vec4 Position_Type;	// xyz holds the world position. w selects the light type (0 directional, 1 point, 2 spot).
		glm::vec4 Direction;		// xyz holds the direction for directional lights and spotlights. A positive w enables shadows.
		glm::vec4 Color_Intensity;	// xyz holds the RGB color. w holds the intensity.
		glm::vec4 Params;			// x = radius, y/z = cosines of the inner/outer cone angles, w = shadow slice index (-1 for no shadow).
	};
}