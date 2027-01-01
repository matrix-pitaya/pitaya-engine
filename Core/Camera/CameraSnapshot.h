#pragma once

#include<Core/Layout/def.h>
#include<Core/Math/Frustum.h>

#include<glm.hpp>

namespace Pitaya::Core
{
	//GPU
	struct STD140_LAYOUT CameraSnapshot
	{
		glm::mat4 View;
		glm::mat4 Projection;
		glm::mat4 ViewProjection;
		glm::vec4 Position;	// Use a vec4 for std140 alignment. The w component is reserved for the camera index.

		inline Pitaya::Core::Frustum CreateFrustum() const noexcept
		{
            return { ViewProjection };
		}
	};
}
