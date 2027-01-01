#pragma once

#include<Runtime/GameScene.h>
#include<Runtime/Component/BoxCollider.h>
#include<Runtime/Component/Light.h>
#include<Runtime/Component/RigidBody.h>
#include<Runtime/Component/Script.h>
#include<Serialize/Serializable.h>
#include<cmath>
#include<string>
#include<utility>

namespace Pitaya::Runtime
{
    struct SceneComponents
    {
    public:
        static void Write(Pitaya::Serialize::SerializeContext& context, GameScene::ECS& ecs, entt::entity entity)
        {
            if (const auto* light = ecs.GetComponent<Light>(entity))
            {
                auto& node = context.GetSubContext("Light");
                node.Write("Type", static_cast<uint32_t>(light->GetType()));
                node.Write("Color", light->GetColor());
                node.Write("Intensity", light->GetIntensity());
                node.Write("CastShadow", light->GetEnableCastShadow());
                node.Write("Radius", light->GetRadius());
                node.Write("InnerAngle", light->GetInnerAngle());
                node.Write("OuterAngle", light->GetOuterAngle());
            }
            if (const auto* collider = ecs.GetComponent<BoxCollider>(entity))
            {
                auto& node = context.GetSubContext("BoxCollider");
                node.Write("Center", collider->GetCenter());
                node.Write("HalfExtents", collider->GetHalfExtents());
                node.Write("IsTrigger", collider->GetIsTrigger());
            }
            if (const auto* body = ecs.GetComponent<RigidBody>(entity))
            {
                auto& node = context.GetSubContext("RigidBody");
                node.Write("Type", static_cast<uint32_t>(body->GetType()));
                node.Write("Mass", body->GetMass());
                node.Write("LinearDamping", body->GetLinearDamping());
                node.Write("AngularDamping", body->GetAngularDamping());
                node.Write("Restitution", body->GetRestitution());
                node.Write("Friction", body->GetFriction());
                node.Write("UseGravity", body->GetUseGravity());
                node.Write("LockPosition", glm::ivec3(body->GetLockPosition()));
                node.Write("LockRotation", glm::ivec3(body->GetLockRotation()));
                node.Write("CollisionLayer", static_cast<uint32_t>(body->GetCollisionLayer()));
                node.Write("CollisionMask", static_cast<uint32_t>(body->GetCollisionMask()));
                node.Write("InitialLinearVelocity", body->GetInitialLinearVelocity());
                node.Write("InitialAngularVelocity", body->GetInitialAngularVelocity());
            }
            if (const auto* script = ecs.GetComponent<Script>(entity))
            {
                // Binding IDs and native physics handles belong to the current scene instance.
                auto& node = context.GetSubContext("Script");
                node.Write("Count", static_cast<uint32_t>(script->GetScriptCount()));
                for (size_t i = 0; i < script->GetScriptCount(); ++i)
                    node.Write(std::to_string(i), script->GetScriptTypeName(i).data());
            }
        }
        static bool Read(const Pitaya::Serialize::DeserializeContext& context, GameScene::ECS& ecs, entt::entity entity)
        {
            Light light;
            RigidBody body;
            BoxCollider collider;
            Script script;
            const bool hasLight = context.HasSubContext("Light");
            const bool hasBody = context.HasSubContext("RigidBody");
            const bool hasCollider = context.HasSubContext("BoxCollider");
            const bool hasScript = context.HasSubContext("Script");
            if (hasLight && !ReadLight(context.GetSubContext("Light"), light))
                return false;
            if (hasBody && !ReadRigidBody(context.GetSubContext("RigidBody"), body))
                return false;
            if (hasCollider && !ReadBoxCollider(context.GetSubContext("BoxCollider"), collider))
                return false;
            if (hasScript)
            {
                const auto& node = context.GetSubContext("Script");
                uint32_t count;
                if (!node.Read("Count", count) || node.GetAllSubKeys().size() != static_cast<size_t>(count) + 1)
                    return false;

                eastl::string name;
                for (uint32_t i = 0; i < count; ++i)
                    if (!node.Read(std::to_string(i), name) || !script.AddScript(name))
                        return false;
            }

            if (hasLight) { ecs.AddComponent<Light>(entity, light); }
            if (hasBody) { ecs.AddComponent<RigidBody>(entity, body); }
            if (hasCollider) { ecs.AddComponent<BoxCollider>(entity, collider); }
            if (hasScript) { ecs.AddComponent<Script>(entity, std::move(script)); }
            return true;
        }

    private:
        static bool IsFinite(glm::vec3 value) noexcept
        {
            return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
        }
        static bool ReadLight(const Pitaya::Serialize::DeserializeContext& node, Light& light)
        {
            uint32_t type;
            glm::vec3 color;
            float intensity, radius, inner, outer;
            bool castShadow;
            if (!node.Read("Type", type) || type > static_cast<uint32_t>(Light::Type::Spot) ||
                !node.Read("Color", color) || !IsFinite(color) ||
                !node.Read("Intensity", intensity) || !std::isfinite(intensity) || intensity < 0 ||
                !node.Read("CastShadow", castShadow) ||
                !node.Read("Radius", radius) || !std::isfinite(radius) || radius <= 0 ||
                !node.Read("InnerAngle", inner) || !node.Read("OuterAngle", outer) ||
                !(0 <= inner && inner <= outer && outer <= 180))
                return false;

            light.SetType(static_cast<Light::Type>(type));
            light.SetColor(color);
            light.SetIntensity(intensity);
            light.SetEnableCastShadow(castShadow);
            light.SetRadius(radius);
            light.SetInnerAngle(inner);
            light.SetOuterAngle(outer);
            return true;
        }
        static bool ReadBoxCollider(const Pitaya::Serialize::DeserializeContext& node, BoxCollider& collider)
        {
            glm::vec3 center, extents;
            bool trigger;
            if (!node.Read("Center", center) || !IsFinite(center) ||
                !node.Read("HalfExtents", extents) || !IsFinite(extents) || glm::any(glm::lessThanEqual(extents, glm::vec3(0))) ||
                !node.Read("IsTrigger", trigger))
                return false;

            collider.SetCenter(center);
            collider.SetHalfExtents(extents);
            collider.SetIsTrigger(trigger);
            return true;
        }
        static bool ReadRigidBody(const Pitaya::Serialize::DeserializeContext& node, RigidBody& body)
        {
            uint32_t type, layer, mask;
            float mass, linearDamping, angularDamping, restitution, friction;
            bool gravity;
            glm::ivec3 position, rotation;
            glm::vec3 linear, angular;
            if (!node.Read("Type", type) || type > static_cast<uint32_t>(Pitaya::Physics::RigidBodyType::Kinematic) ||
                !node.Read("Mass", mass) || !std::isfinite(mass) || mass < 0 ||
                (type == static_cast<uint32_t>(Pitaya::Physics::RigidBodyType::Dynamic) && mass == 0) ||
                !node.Read("LinearDamping", linearDamping) || !(0 <= linearDamping && linearDamping <= 1) ||
                !node.Read("AngularDamping", angularDamping) || !(0 <= angularDamping && angularDamping <= 1) ||
                !node.Read("Restitution", restitution) || !(0 <= restitution && restitution <= 1) ||
                !node.Read("Friction", friction) || !std::isfinite(friction) || friction < 0 ||
                !node.Read("UseGravity", gravity) ||
                !node.Read("LockPosition", position) || position != glm::clamp(position, 0, 1) ||
                !node.Read("LockRotation", rotation) || rotation != glm::clamp(rotation, 0, 1) ||
                !node.Read("CollisionLayer", layer) || !node.Read("CollisionMask", mask) ||
                !node.Read("InitialLinearVelocity", linear) || !IsFinite(linear) ||
                !node.Read("InitialAngularVelocity", angular) || !IsFinite(angular))
                return false;

            body.SetType(static_cast<Pitaya::Physics::RigidBodyType>(type));
            body.SetMass(mass);
            body.SetLinearDamping(linearDamping);
            body.SetAngularDamping(angularDamping);
            body.SetRestitution(restitution);
            body.SetFriction(friction);
            body.SetUseGravity(gravity);
            body.SetLockPosition(glm::bvec3(position));
            body.SetLockRotation(glm::bvec3(rotation));
            body.SetCollisionLayer(static_cast<Pitaya::Physics::CollisionLayer>(layer));
            body.SetCollisionMask(static_cast<Pitaya::Physics::CollisionLayer>(mask));
            body.SetInitialLinearVelocity(linear);
            body.SetInitialAngularVelocity(angular);
            return true;
        }
    };
}
