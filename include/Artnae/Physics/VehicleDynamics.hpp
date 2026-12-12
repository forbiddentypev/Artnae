#pragma once

#include <Artnae/Physics/PhysicsWorld.hpp>

namespace Artnae::Physics
{
    struct VehicleDescription
    {
        float Mass = 1200.0F;
        float Wheelbase = 2.6F;
        float TrackWidth = 1.6F;
        float MaximumEngineForce = 7000.0F;
        float MaximumBrakeForce = 12000.0F;
        float MaximumSteeringAngleRadians = 0.55F;
        float MaximumSpeed = 70.0F;
        float RollingResistance = 25.0F;
        float AerodynamicDrag = 0.35F;
        float LateralGrip = 4.0F;
    };

    struct VehicleInput
    {
        float Throttle = 0.0F; // -1 reverse, +1 forward
        float Brake = 0.0F;
        float Steering = 0.0F; // -1 left, +1 right
    };

    class VehicleDynamics
    {
    public:
        explicit VehicleDynamics(VehicleDescription Description = {}) noexcept;
        [[nodiscard]] bool Apply(PhysicsWorld& World, RigidBodyId BodyId,
            VehicleInput Input, double DeltaSeconds, std::string& ErrorMessage) const;
        [[nodiscard]] const VehicleDescription& GetDescription() const noexcept;

    private:
        VehicleDescription Description;
    };
}
