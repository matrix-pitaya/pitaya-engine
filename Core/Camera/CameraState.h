#pragma once

#include<Core/Camera/CameraType.h>
#include<Core/Camera/CameraSnapshot.h>

#define GLM_ENABLE_EXPERIMENTAL
#include<gtx/euler_angles.hpp>

namespace Pitaya::Core
{
	struct CameraState
	{
        CameraType Type = CameraType::Perspective;

        // Perspective projection
        float FovDegrees = 45.0f;         // Vertical field of view in degrees.
        float AspectRatio = 16.0f / 9.0f; // Window or viewport width divided by height.

        // Orthographic projection
        float OrthoSize = 5.0f;            // Full view height, split equally above and below the center.

        // Clipping planes shared by both projections
        float NearClip = 0.1f;
        float FarClip = 100.0f;

        inline CameraSnapshot BuildSnapshot(glm::vec3 position, glm::vec3 forward, glm::vec3 up) const
        {
            CameraSnapshot snapshot;
            const glm::vec3 cameraPos = position;
            const glm::vec3 cameraForward = forward;
            const glm::vec3 cameraUp = up;
            snapshot.View = glm::lookAt(cameraPos,  // Camera position in world space
                cameraPos + cameraForward,          // Look-at target
                cameraUp);                          // Camera up direction

            if (Type == CameraType::Perspective)
            {
                snapshot.Projection = glm::perspective(
                    glm::radians(FovDegrees), // Vertical field of view in radians
                    AspectRatio,              // Aspect ratio
                    NearClip,                 // Near plane
                    FarClip);                 // Far plane
            }
            else
            {
                const float halfHeight = OrthoSize * 0.5f;
                const float halfWidth = halfHeight * AspectRatio;
                snapshot.Projection = glm::ortho(
                    -halfWidth, halfWidth,   // Left and right bounds
                    -halfHeight, halfHeight, // Bottom and top bounds
                    NearClip, FarClip);      // Near and far planes
            }

            snapshot.ViewProjection = snapshot.Projection * snapshot.View;
            snapshot.Position = glm::vec4(cameraPos, 1.0f);
            return snapshot;
        }
	};
}
