#include <Artnae/Physics/PhysicsWorld.hpp>

#include <Artnae/Math/Functions.hpp>

#include <btBulletDynamicsCommon.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace Artnae::Physics
{
    namespace
    {
        bool IsFinite(Math::Vector3 Value) noexcept
        {
            return std::isfinite(Value.X) && std::isfinite(Value.Y) && std::isfinite(Value.Z);
        }

        bool IsFinite(Math::Quaternion Value) noexcept
        {
            return std::isfinite(Value.X) && std::isfinite(Value.Y) && std::isfinite(Value.Z) &&
                std::isfinite(Value.W);
        }

        btVector3 ToBullet(Math::Vector3 Value) noexcept
        {
            return {Value.X, Value.Y, Value.Z};
        }

        Math::Vector3 FromBullet(const btVector3& Value) noexcept
        {
            return {Value.x(), Value.y(), Value.z()};
        }

        btQuaternion ToBullet(Math::Quaternion Value) noexcept
        {
            return {Value.X, Value.Y, Value.Z, Value.W};
        }

        Math::Quaternion FromBullet(const btQuaternion& Value) noexcept
        {
            return {Value.x(), Value.y(), Value.z(), Value.w()};
        }
    }

    struct PhysicsWorld::Implementation
    {
        struct BodyRecord
        {
            std::unique_ptr<btCollisionShape> Shape;
            std::unique_ptr<btDefaultMotionState> MotionState;
            std::unique_ptr<btRigidBody> Body;
        };

        ~Implementation()
        {
            if (World != nullptr)
            {
                for (auto& [Id, Record] : Bodies)
                {
                    (void)Id;
                    World->removeRigidBody(Record->Body.get());
                }
            }
        }

        std::unique_ptr<btDefaultCollisionConfiguration> CollisionConfiguration;
        std::unique_ptr<btCollisionDispatcher> Dispatcher;
        std::unique_ptr<btBroadphaseInterface> Broadphase;
        std::unique_ptr<btSequentialImpulseConstraintSolver> Solver;
        std::unique_ptr<btDiscreteDynamicsWorld> World;
        std::unordered_map<RigidBodyId, std::unique_ptr<BodyRecord>> Bodies;
        float FixedTimeStep = 1.0F / 60.0F;
        std::uint32_t MaximumSubsteps = 8;
        RigidBodyId NextBodyId = 1;
    };

    PhysicsWorld::PhysicsWorld() noexcept = default;
    PhysicsWorld::~PhysicsWorld() { Shutdown(); }
    PhysicsWorld::PhysicsWorld(PhysicsWorld&& Other) noexcept = default;
    PhysicsWorld& PhysicsWorld::operator=(PhysicsWorld&& Other) noexcept = default;

    bool PhysicsWorld::Initialize(const PhysicsWorldDescription& Description, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (IsInitialized())
        {
            ErrorMessage = "Physics world is already initialized.";
            return false;
        }
        if (!IsFinite(Description.Gravity) || !std::isfinite(Description.FixedTimeStep) ||
            Description.FixedTimeStep <= 0.0F || Description.MaximumSubsteps == 0 ||
            Description.MaximumSubsteps > static_cast<std::uint32_t>(std::numeric_limits<int>::max()))
        {
            ErrorMessage = "Physics world gravity and fixed-step settings are invalid.";
            return false;
        }

        auto NewImplementation = std::make_unique<Implementation>();
        NewImplementation->FixedTimeStep = Description.FixedTimeStep;
        NewImplementation->MaximumSubsteps = Description.MaximumSubsteps;
        NewImplementation->CollisionConfiguration = std::make_unique<btDefaultCollisionConfiguration>();
        NewImplementation->Dispatcher =
            std::make_unique<btCollisionDispatcher>(NewImplementation->CollisionConfiguration.get());
        NewImplementation->Broadphase = std::make_unique<btDbvtBroadphase>();
        NewImplementation->Solver = std::make_unique<btSequentialImpulseConstraintSolver>();
        NewImplementation->World = std::make_unique<btDiscreteDynamicsWorld>(
            NewImplementation->Dispatcher.get(), NewImplementation->Broadphase.get(),
            NewImplementation->Solver.get(), NewImplementation->CollisionConfiguration.get());
        NewImplementation->World->setGravity(ToBullet(Description.Gravity));
        Impl = std::move(NewImplementation);
        return true;
    }

    void PhysicsWorld::Shutdown() noexcept
    {
        Impl.reset();
    }

    bool PhysicsWorld::IsInitialized() const noexcept
    {
        return Impl != nullptr;
    }

    bool PhysicsWorld::CreateRigidBody(
        const RigidBodyDescription& Description,
        RigidBodyId& BodyId,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        BodyId = 0;
        if (!IsInitialized())
        {
            ErrorMessage = "Physics world is not initialized.";
            return false;
        }
        if (!IsFinite(Description.Position) || !IsFinite(Description.Rotation) ||
            !std::isfinite(Description.Mass) || Description.Mass < 0.0F ||
            !std::isfinite(Description.Friction) || Description.Friction < 0.0F ||
            !std::isfinite(Description.Restitution) || Description.Restitution < 0.0F ||
            Description.Restitution > 1.0F)
        {
            ErrorMessage = "Rigid body transform, mass, friction, or restitution is invalid.";
            return false;
        }
        const float RotationLength = std::sqrt(Description.Rotation.X * Description.Rotation.X +
            Description.Rotation.Y * Description.Rotation.Y + Description.Rotation.Z * Description.Rotation.Z +
            Description.Rotation.W * Description.Rotation.W);
        if (!std::isfinite(RotationLength) || RotationLength <= std::numeric_limits<float>::epsilon())
        {
            ErrorMessage = "Rigid body rotation must be a nonzero finite quaternion.";
            return false;
        }
        if (Impl->NextBodyId == 0)
        {
            ErrorMessage = "Rigid body identifier capacity has been exhausted.";
            return false;
        }

        auto Record = std::make_unique<Implementation::BodyRecord>();
        switch (Description.Shape)
        {
        case CollisionShapeType::Box:
            if (!IsFinite(Description.HalfExtents) || Description.HalfExtents.X <= 0.0F ||
                Description.HalfExtents.Y <= 0.0F || Description.HalfExtents.Z <= 0.0F)
            {
                ErrorMessage = "Box half extents must be finite and positive.";
                return false;
            }
            Record->Shape = std::make_unique<btBoxShape>(ToBullet(Description.HalfExtents));
            break;
        case CollisionShapeType::Sphere:
            if (!std::isfinite(Description.Radius) || Description.Radius <= 0.0F)
            {
                ErrorMessage = "Sphere radius must be finite and positive.";
                return false;
            }
            Record->Shape = std::make_unique<btSphereShape>(Description.Radius);
            break;
        default:
            ErrorMessage = "Rigid body collision shape type is invalid.";
            return false;
        }

        const Math::Quaternion Rotation = Math::Normalize(Description.Rotation);
        const btTransform InitialTransform(ToBullet(Rotation), ToBullet(Description.Position));
        Record->MotionState = std::make_unique<btDefaultMotionState>(InitialTransform);
        btVector3 LocalInertia(0.0F, 0.0F, 0.0F);
        if (Description.Mass > 0.0F)
        {
            Record->Shape->calculateLocalInertia(Description.Mass, LocalInertia);
        }
        btRigidBody::btRigidBodyConstructionInfo ConstructionInfo(
            Description.Mass, Record->MotionState.get(), Record->Shape.get(), LocalInertia);
        ConstructionInfo.m_friction = Description.Friction;
        ConstructionInfo.m_restitution = Description.Restitution;
        Record->Body = std::make_unique<btRigidBody>(ConstructionInfo);

        const RigidBodyId NewBodyId = Impl->NextBodyId++;
        const auto [BodyIt, Inserted] = Impl->Bodies.emplace(NewBodyId, std::move(Record));
        if (!Inserted)
        {
            ErrorMessage = "Rigid body identifier collided with an existing body.";
            return false;
        }
        Impl->World->addRigidBody(BodyIt->second->Body.get());
        BodyId = NewBodyId;
        return true;
    }

    bool PhysicsWorld::DestroyRigidBody(RigidBodyId BodyId) noexcept
    {
        if (!IsInitialized())
        {
            return false;
        }
        const auto It = Impl->Bodies.find(BodyId);
        if (It == Impl->Bodies.end())
        {
            return false;
        }
        Impl->World->removeRigidBody(It->second->Body.get());
        Impl->Bodies.erase(It);
        return true;
    }

    std::uint32_t PhysicsWorld::Step(double DeltaSeconds, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "Physics world is not initialized.";
            return 0;
        }
        if (!std::isfinite(DeltaSeconds) || DeltaSeconds < 0.0 ||
            DeltaSeconds > static_cast<double>(std::numeric_limits<btScalar>::max()))
        {
            ErrorMessage = "Physics delta time must be finite and non-negative.";
            return 0;
        }
        const int Steps = Impl->World->stepSimulation(static_cast<btScalar>(DeltaSeconds),
            static_cast<int>(Impl->MaximumSubsteps), static_cast<btScalar>(Impl->FixedTimeStep));
        const int ExecutedSteps = std::clamp(Steps, 0, static_cast<int>(Impl->MaximumSubsteps));
        return static_cast<std::uint32_t>(ExecutedSteps);
    }

    bool PhysicsWorld::GetTransform(
        RigidBodyId BodyId,
        RigidBodyTransform& Transform,
        std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "Physics world is not initialized.";
            return false;
        }
        const auto It = Impl->Bodies.find(BodyId);
        if (It == Impl->Bodies.end())
        {
            ErrorMessage = "Rigid body identifier was not found.";
            return false;
        }
        btTransform BodyTransform;
        It->second->Body->getMotionState()->getWorldTransform(BodyTransform);
        Transform.Position = FromBullet(BodyTransform.getOrigin());
        Transform.Rotation = FromBullet(BodyTransform.getRotation());
        return true;
    }

    bool PhysicsWorld::SetLinearVelocity(
        RigidBodyId BodyId,
        Math::Vector3 Velocity,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "Physics world is not initialized.";
            return false;
        }
        if (!IsFinite(Velocity))
        {
            ErrorMessage = "Rigid body velocity must be finite.";
            return false;
        }
        const auto It = Impl->Bodies.find(BodyId);
        if (It == Impl->Bodies.end())
        {
            ErrorMessage = "Rigid body identifier was not found.";
            return false;
        }
        if (It->second->Body->getInvMass() == btScalar(0.0))
        {
            ErrorMessage = "Static rigid bodies cannot be assigned a linear velocity.";
            return false;
        }
        It->second->Body->setLinearVelocity(ToBullet(Velocity));
        It->second->Body->activate(true);
        return true;
    }

    bool PhysicsWorld::GetLinearVelocity(RigidBodyId BodyId, Math::Vector3& Velocity,
        std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "Physics world is not initialized.";
            return false;
        }
        const auto It = Impl->Bodies.find(BodyId);
        if (It == Impl->Bodies.end())
        {
            ErrorMessage = "Rigid body identifier was not found.";
            return false;
        }
        Velocity = FromBullet(It->second->Body->getLinearVelocity());
        return true;
    }

    bool PhysicsWorld::ApplyCentralForce(
        RigidBodyId BodyId,
        Math::Vector3 Force,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "Physics world is not initialized.";
            return false;
        }
        if (!IsFinite(Force))
        {
            ErrorMessage = "Rigid body force must be finite.";
            return false;
        }
        const auto It = Impl->Bodies.find(BodyId);
        if (It == Impl->Bodies.end())
        {
            ErrorMessage = "Rigid body identifier was not found.";
            return false;
        }
        if (It->second->Body->getInvMass() == btScalar(0.0))
        {
            ErrorMessage = "Forces cannot be applied to a static rigid body.";
            return false;
        }
        It->second->Body->applyCentralForce(ToBullet(Force));
        It->second->Body->activate(true);
        return true;
    }

    bool PhysicsWorld::ApplyTorque(RigidBodyId BodyId, Math::Vector3 Torque,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "Physics world is not initialized.";
            return false;
        }
        if (!IsFinite(Torque))
        {
            ErrorMessage = "Rigid body torque must be finite.";
            return false;
        }
        const auto It = Impl->Bodies.find(BodyId);
        if (It == Impl->Bodies.end())
        {
            ErrorMessage = "Rigid body identifier was not found.";
            return false;
        }
        if (It->second->Body->getInvMass() == btScalar(0.0))
        {
            ErrorMessage = "Torque cannot be applied to a static rigid body.";
            return false;
        }
        It->second->Body->applyTorque(ToBullet(Torque));
        It->second->Body->activate(true);
        return true;
    }
}
