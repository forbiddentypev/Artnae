#pragma once

#include <Artnae/Math/Vector3.hpp>
#include <Artnae/Physics/RigidBody.hpp>

#include <cstdint>
#include <memory>
#include <string>

namespace Artnae::Physics
{
    struct PhysicsWorldDescription
    {
        Math::Vector3 Gravity{0.0F, -9.81F, 0.0F};
        float FixedTimeStep = 1.0F / 60.0F;
        std::uint32_t MaximumSubsteps = 8;
    };

    class PhysicsWorld
    {
    public:
        PhysicsWorld() noexcept;
        ~PhysicsWorld();

        PhysicsWorld(const PhysicsWorld&) = delete;
        PhysicsWorld& operator=(const PhysicsWorld&) = delete;
        PhysicsWorld(PhysicsWorld&& Other) noexcept;
        PhysicsWorld& operator=(PhysicsWorld&& Other) noexcept;

        [[nodiscard]] bool Initialize(const PhysicsWorldDescription& Description, std::string& ErrorMessage);
        void Shutdown() noexcept;
        [[nodiscard]] bool IsInitialized() const noexcept;
        [[nodiscard]] bool CreateRigidBody(const RigidBodyDescription& Description,
            RigidBodyId& BodyId, std::string& ErrorMessage);
        [[nodiscard]] bool DestroyRigidBody(RigidBodyId BodyId) noexcept;
        [[nodiscard]] std::uint32_t Step(double DeltaSeconds, std::string& ErrorMessage);
        [[nodiscard]] bool GetTransform(RigidBodyId BodyId, RigidBodyTransform& Transform,
            std::string& ErrorMessage) const;
        [[nodiscard]] bool SetLinearVelocity(RigidBodyId BodyId, Math::Vector3 Velocity,
            std::string& ErrorMessage);
        [[nodiscard]] bool GetLinearVelocity(RigidBodyId BodyId, Math::Vector3& Velocity,
            std::string& ErrorMessage) const;
        [[nodiscard]] bool ApplyCentralForce(RigidBodyId BodyId, Math::Vector3 Force,
            std::string& ErrorMessage);
        [[nodiscard]] bool ApplyTorque(RigidBodyId BodyId, Math::Vector3 Torque,
            std::string& ErrorMessage);

    private:
        struct Implementation;
        std::unique_ptr<Implementation> Impl;
    };
}
