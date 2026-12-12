#include <Artnae/Physics/VehicleDynamics.hpp>

#include <Artnae/Math/Functions.hpp>

#include <algorithm>
#include <cmath>

namespace Artnae::Physics
{
    namespace
    {
        bool IsFinite(VehicleInput Input) noexcept
        {
            return std::isfinite(Input.Throttle) && std::isfinite(Input.Brake) &&
                std::isfinite(Input.Steering);
        }

        bool IsValid(VehicleDescription Description) noexcept
        {
            return std::isfinite(Description.Mass) && Description.Mass > 0.0F &&
                std::isfinite(Description.Wheelbase) && Description.Wheelbase > 0.0F &&
                std::isfinite(Description.TrackWidth) && Description.TrackWidth > 0.0F &&
                std::isfinite(Description.MaximumEngineForce) && Description.MaximumEngineForce >= 0.0F &&
                std::isfinite(Description.MaximumBrakeForce) && Description.MaximumBrakeForce >= 0.0F &&
                std::isfinite(Description.MaximumSteeringAngleRadians) &&
                    Description.MaximumSteeringAngleRadians >= 0.0F &&
                    Description.MaximumSteeringAngleRadians <= 1.2F &&
                std::isfinite(Description.MaximumSpeed) && Description.MaximumSpeed > 0.0F &&
                std::isfinite(Description.RollingResistance) && Description.RollingResistance >= 0.0F &&
                std::isfinite(Description.AerodynamicDrag) && Description.AerodynamicDrag >= 0.0F &&
                std::isfinite(Description.LateralGrip) && Description.LateralGrip >= 0.0F;
        }

        Math::Vector3 Rotate(Math::Quaternion Rotation, Math::Vector3 Vector)
        {
            Rotation = Math::Normalize(Rotation);
            const Math::Vector3 Q{Rotation.X, Rotation.Y, Rotation.Z};
            const Math::Vector3 TwiceCross = Math::Multiply(Math::Cross(Q, Vector), 2.0F);
            return Math::Add(Vector, Math::Add(Math::Multiply(TwiceCross, Rotation.W),
                Math::Cross(Q, TwiceCross)));
        }
    }

    VehicleDynamics::VehicleDynamics(VehicleDescription Description) noexcept
        : Description(Description)
    {
    }

    bool VehicleDynamics::Apply(PhysicsWorld& World, RigidBodyId BodyId,
        VehicleInput Input, double DeltaSeconds, std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        if (!IsValid(Description) || !IsFinite(Input) || !std::isfinite(DeltaSeconds) || DeltaSeconds <= 0.0)
        {
            ErrorMessage = "Vehicle description, controls, or timestep are invalid.";
            return false;
        }
        Input.Throttle = std::clamp(Input.Throttle, -1.0F, 1.0F);
        Input.Brake = std::clamp(Input.Brake, 0.0F, 1.0F);
        Input.Steering = std::clamp(Input.Steering, -1.0F, 1.0F);

        RigidBodyTransform Transform;
        Math::Vector3 Velocity;
        if (!World.GetTransform(BodyId, Transform, ErrorMessage) ||
            !World.GetLinearVelocity(BodyId, Velocity, ErrorMessage)) return false;
        Math::Vector3 Forward;
        try
        {
            Forward = Rotate(Transform.Rotation, {0.0F, 0.0F, -1.0F});
        }
        catch (const std::exception& Exception)
        {
            ErrorMessage = Exception.what();
            return false;
        }

        const float LongitudinalSpeed = Math::Dot(Velocity, Forward);
        const Math::Vector3 LateralVelocity = Math::Subtract(Velocity,
            Math::Multiply(Forward, LongitudinalSpeed));
        float EngineForce = Input.Throttle * Description.MaximumEngineForce;
        if ((LongitudinalSpeed >= Description.MaximumSpeed && EngineForce > 0.0F) ||
            (LongitudinalSpeed <= -Description.MaximumSpeed && EngineForce < 0.0F)) EngineForce = 0.0F;
        float BrakeForce = 0.0F;
        if (std::abs(LongitudinalSpeed) > 1.0e-4F && Input.Brake > 0.0F)
        {
            const float StoppingForce = Description.Mass * std::abs(LongitudinalSpeed) /
                static_cast<float>(DeltaSeconds);
            BrakeForce = -std::copysign(std::min(Description.MaximumBrakeForce * Input.Brake,
                StoppingForce), LongitudinalSpeed);
        }
        const float Speed = Math::Length(Velocity);
        const Math::Vector3 Drag = Math::Multiply(Velocity,
            -(Description.RollingResistance + Description.AerodynamicDrag * Speed));
        const Math::Vector3 Grip = Math::Multiply(LateralVelocity, -Description.Mass * Description.LateralGrip);
        const Math::Vector3 Force = Math::Add(Math::Add(Math::Multiply(Forward, EngineForce + BrakeForce), Drag), Grip);

        const float SteeringAngle = Input.Steering * Description.MaximumSteeringAngleRadians;
        const float SteeringSign = LongitudinalSpeed < 0.0F ? -1.0F : 1.0F;
        const float YawTorque = std::abs(LongitudinalSpeed) < 1.0e-3F ? 0.0F :
            SteeringSign * Description.Mass * LongitudinalSpeed * LongitudinalSpeed *
                std::tan(SteeringAngle) * Description.TrackWidth / (2.0F * Description.Wheelbase);
        const Math::Vector3 Torque{0.0F, YawTorque, 0.0F};
        if (!std::isfinite(Force.X) || !std::isfinite(Force.Y) || !std::isfinite(Force.Z) ||
            !std::isfinite(YawTorque))
        {
            ErrorMessage = "Vehicle dynamics produced a non-finite force or torque.";
            return false;
        }
        return World.ApplyCentralForce(BodyId, Force, ErrorMessage) && World.ApplyTorque(BodyId, Torque, ErrorMessage);
    }

    const VehicleDescription& VehicleDynamics::GetDescription() const noexcept
    {
        return Description;
    }
}
