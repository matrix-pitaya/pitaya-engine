#pragma once

#include<Physics/Common/RigidBodyType.h>

#include<cstdint>
#include<glm.hpp>
#include<gtc/quaternion.hpp>

namespace Pitaya::Physics
{
    struct BodyDescription
    {
        RigidBodyType BodyType = RigidBodyType::Static;
        glm::vec3 Position = glm::vec3(0.0f);
        glm::quat Rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        glm::vec3 HalfExtents = glm::vec3(0.5f);

        float Mass = 1.0f;
        float LinearDamping = 0.0f;
        float AngularDamping = 0.0f;
        float Restitution = 0.0f;
        float Friction = 0.5f;
        glm::bvec3 LockPosition = glm::bvec3(false);
        glm::bvec3 LockRotation = glm::bvec3(false);
        bool UseGravity = true;
        uint32_t CollisionLayer = 1;
        uint32_t CollisionMask = 0xFFFFFFFF;

        glm::vec3 InitialLinearVelocity = glm::vec3(0.0f);
        glm::vec3 InitialAngularVelocity = glm::vec3(0.0f);
        bool HasBoxCollider = true;
        glm::vec3 BoxCenter = glm::vec3(0.0f);
    };
}
