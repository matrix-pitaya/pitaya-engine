#include<Physics/Frontend/PhysicsSimulator.h>
#include<Core/Allocate/Allocate.h>
#include<Physics/Command/CreateBodyCommand.h>
#include<Physics/Command/SetTransformCommand.h>
#include<Physics/Specific/BodyTransform.h>

#include<eastl/vector.h>
#include<cmath>
#include<memory>
#include<utility>

#if defined(PITAYA_PHYSICS_BULLET)
#include<BulletCollision/CollisionShapes/btCompoundShape.h>
#include<BulletCollision/CollisionShapes/btEmptyShape.h>
#include<btBulletDynamicsCommon.h>

namespace
{
    struct BulletWorld
    {
        btDefaultCollisionConfiguration CollisionConfiguration;
        btCollisionDispatcher Dispatcher{ &CollisionConfiguration };
        btDbvtBroadphase Broadphase;
        btSequentialImpulseConstraintSolver Solver;
        btEmptyShape EmptyShape;
        btDiscreteDynamicsWorld DynamicsWorld{ &Dispatcher, &Broadphase, &Solver, &CollisionConfiguration };

        // The registry is destroyed before the Bullet world.
        Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody> Bodies;

        BulletWorld()
        {
            DynamicsWorld.getSolverInfo().m_numIterations = 10;
            DynamicsWorld.setGravity(btVector3(0.0f, -9.8f, 0.0f));
        }
    };
    struct BulletPhysicsContext
    {
        BulletWorld* World;
    };
    btVector3 ToBullet(const glm::vec3& v)
    {
        return { v.x, v.y, v.z };
    }
    glm::vec3 FromBullet(const btVector3& v)
    {
        return { v.x(), v.y(), v.z() };
    }
    bool IsFinite(const glm::vec3& v)
    {
        return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
    }
    bool TryMakeTransform(const glm::vec3& position, const glm::quat& rotation, btTransform& transform)
    {
        const float squaredLength = glm::dot(rotation, rotation);
        if (!IsFinite(position) || !std::isfinite(squaredLength) || squaredLength <= 0.0f) { return false; }

        transform = btTransform(
            btQuaternion(rotation.x, rotation.y, rotation.z, rotation.w) / std::sqrt(squaredLength),
            ToBullet(position));
        return true;
    }
    btVector3 UnlockedAxes(const glm::bvec3& locked)
    {
        return { locked.x ? 0.0f : 1.0f, locked.y ? 0.0f : 1.0f, locked.z ? 0.0f : 1.0f };
    }
}

struct Pitaya::Physics::PhysicsBody
{
    PhysicsBody() = default;
    ~PhysicsBody() { Destroy(); }
    PhysicsBody(const PhysicsBody&) = delete;
    PhysicsBody& operator=(const PhysicsBody&) = delete;
    PhysicsBody(PhysicsBody&& other) noexcept
        : Shape(std::exchange(other.Shape, nullptr)), CompoundShape(std::exchange(other.CompoundShape, nullptr)),
        MotionState(std::exchange(other.MotionState, nullptr)),
        Body(std::exchange(other.Body, nullptr)), World(std::exchange(other.World, nullptr)) { }
    PhysicsBody& operator=(PhysicsBody&& other) noexcept
    {
        if (this == &other) { return *this; }

        Destroy();
        Shape = std::exchange(other.Shape, nullptr);
        CompoundShape = std::exchange(other.CompoundShape, nullptr);
        MotionState = std::exchange(other.MotionState, nullptr);
        Body = std::exchange(other.Body, nullptr);
        World = std::exchange(other.World, nullptr);
        return *this;
    }

    void Destroy() noexcept
    {
        if (World && Body && Body->isInWorld()) { World->removeRigidBody(Body); }
        World = nullptr;
        Pitaya::Core::Delete(std::exchange(Body, nullptr));
        Pitaya::Core::Delete(std::exchange(MotionState, nullptr));
        Pitaya::Core::Delete(std::exchange(CompoundShape, nullptr));
        Pitaya::Core::Delete(std::exchange(Shape, nullptr));
    }

    btBoxShape* Shape = nullptr;
    btCompoundShape* CompoundShape = nullptr;
    btDefaultMotionState* MotionState = nullptr;
    btRigidBody* Body = nullptr;
    btDiscreteDynamicsWorld* World = nullptr;
};

void Pitaya::Physics::PhysicsSimulator::InitializePhysicsContext()
{
    auto* world = Pitaya::Core::New<BulletWorld>();
    std::construct_at(&backendStorage.Cast<BulletPhysicsContext>(), BulletPhysicsContext{ world });
}
void Pitaya::Physics::PhysicsSimulator::ReleasePhysicsContext() noexcept
{
    auto& context = backendStorage.Cast<BulletPhysicsContext>();
    Pitaya::Core::Delete(std::exchange(context.World, nullptr));
    std::destroy_at(&context);
}
Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle Pitaya::Physics::PhysicsSimulator::CreateBody(const Pitaya::Physics::CreateBodyCommand& command)
{
    const auto& description = command.Description;
    const bool dynamic = description.BodyType == Pitaya::Physics::RigidBodyType::Dynamic;
    const bool kinematic = description.BodyType == Pitaya::Physics::RigidBodyType::Kinematic;
    btTransform transform;
    if ((!dynamic && !kinematic && description.BodyType != Pitaya::Physics::RigidBodyType::Static) ||
        !TryMakeTransform(description.Position, description.Rotation, transform) ||
        (description.HasBoxCollider && (!IsFinite(description.HalfExtents) || !IsFinite(description.BoxCenter) ||
            description.HalfExtents.x <= 0.0f || description.HalfExtents.y <= 0.0f || description.HalfExtents.z <= 0.0f)) ||
        (dynamic && (!std::isfinite(description.Mass) || description.Mass <= 0.0f ||
            !IsFinite(description.InitialLinearVelocity) || !IsFinite(description.InitialAngularVelocity))) ||
        !std::isfinite(description.LinearDamping) || !std::isfinite(description.AngularDamping) ||
        !std::isfinite(description.Restitution) || !std::isfinite(description.Friction))
    {
        return Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle::Invalid;
    }

    auto* world = backendStorage.Cast<BulletPhysicsContext>().World;
    Pitaya::Physics::PhysicsBody record;
    btCollisionShape* shape = &world->EmptyShape;
    if (description.HasBoxCollider)
    {
        record.Shape = Pitaya::Core::New<btBoxShape>(ToBullet(description.HalfExtents));
        shape = record.Shape;
        if (description.BoxCenter != glm::vec3(0.0f))
        {
            auto childTransform = btTransform::getIdentity();
            childTransform.setOrigin(ToBullet(description.BoxCenter));
            record.CompoundShape = Pitaya::Core::New<btCompoundShape>(false, 1);
            record.CompoundShape->addChildShape(childTransform, record.Shape);
            shape = record.CompoundShape;
        }
    }
    record.MotionState = Pitaya::Core::New<btDefaultMotionState>(transform);
    const btScalar mass = dynamic ? description.Mass : 0.0f;
    btVector3 inertia(0.0f, 0.0f, 0.0f);
    // Bodies without a collider have no shape-derived angular inertia.
    if (dynamic && record.Shape) { shape->calculateLocalInertia(mass, inertia); }

    btRigidBody::btRigidBodyConstructionInfo info(mass, record.MotionState, shape, inertia);
    info.m_linearDamping = description.LinearDamping;
    info.m_angularDamping = description.AngularDamping;
    info.m_restitution = description.Restitution;
    info.m_friction = description.Friction;

    record.Body = Pitaya::Core::New<btRigidBody>(info);
    if (dynamic)
    {
        const auto linearFactor = UnlockedAxes(description.LockPosition);
        const auto angularFactor = UnlockedAxes(description.LockRotation);
        record.Body->setLinearFactor(linearFactor);
        record.Body->setAngularFactor(angularFactor);
        record.Body->setLinearVelocity(ToBullet(description.InitialLinearVelocity) * linearFactor);
        record.Body->setAngularVelocity(ToBullet(description.InitialAngularVelocity) * angularFactor);
        if (!description.UseGravity)
        {
            record.Body->setFlags(record.Body->getFlags() | BT_DISABLE_WORLD_GRAVITY);
        }
    }
    else if (kinematic)
    {
        record.Body->setCollisionFlags(
            (record.Body->getCollisionFlags() & ~btCollisionObject::CF_STATIC_OBJECT) | btCollisionObject::CF_KINEMATIC_OBJECT);
        record.Body->setActivationState(DISABLE_DEACTIVATION);
    }

    // Keep native ownership local until the registry has allocated the handle.
    const auto handle = world->Bodies.Emplace(Pitaya::Physics::PhysicsBody{});
    auto* stored = world->Bodies.Get(handle);
    *stored = std::move(record);
    stored->World = &world->DynamicsWorld;
    world->DynamicsWorld.addRigidBody(stored->Body,
        description.HasBoxCollider ? static_cast<int>(description.CollisionLayer) : 0,
        description.HasBoxCollider ? static_cast<int>(description.CollisionMask) : 0);
    return handle;
}
void Pitaya::Physics::PhysicsSimulator::DestroyBody(Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle handle)
{
    auto* world = backendStorage.Cast<BulletPhysicsContext>().World;
    if (auto* record = world->Bodies.Get(handle))
    {
        record->Destroy();
        world->Bodies.Remove(handle);
    }
}
void Pitaya::Physics::PhysicsSimulator::SetBodyTransform(const Pitaya::Physics::SetTransformCommand& command)
{
    auto* world = backendStorage.Cast<BulletPhysicsContext>().World;
    auto* record = world->Bodies.Get(command.Handle);
    btTransform transform;
    if (!record || !TryMakeTransform(command.Position, command.Rotation, transform))
        return;

    record->Body->setCenterOfMassTransform(transform);
    record->MotionState->setWorldTransform(transform);
    record->Body->activate(true);
    world->DynamicsWorld.updateSingleAabb(record->Body);
}
void Pitaya::Physics::PhysicsSimulator::StepSimulation(float fixedDelta)
{
    backendStorage.Cast<BulletPhysicsContext>().World->DynamicsWorld.stepSimulation(fixedDelta, 0);
}
void Pitaya::Physics::PhysicsSimulator::CaptureSnapshot(eastl::vector<Pitaya::Physics::BodyTransform>& out) const
{
    out.clear();
    for (const auto [handle, record] : backendStorage.Cast<BulletPhysicsContext>().World->Bodies.Each())
    {
        const btTransform& transform = record.Body->getWorldTransform();
        const btQuaternion rotation = transform.getRotation();
        out.push_back({
            handle,
            FromBullet(transform.getOrigin()),
            glm::quat(rotation.w(), rotation.x(), rotation.y(), rotation.z()),
            FromBullet(record.Body->getLinearVelocity()),
            FromBullet(record.Body->getAngularVelocity())
        });
    }
}
#endif
