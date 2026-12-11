#pragma once

#include <Artnae/Math/Quaternion.hpp>
#include <Artnae/Math/Vector3.hpp>

#include <cstdint>

namespace Artnae::Physics
{
    using RigidBodyId = std::uint64_t;

    enum class CollisionShapeType
    {
        Box,
        Sphere
    };

    struct RigidBodyDescription
    {
        CollisionShapeType Shape = CollisionShapeType::Box;
        Math::Vector3 HalfExtents{0.5F, 0.5F, 0.5F};
        float Radius = 0.5F;
        float Mass = 1.0F;
        float Friction = 0.5F;
        float Restitution = 0.0F;
        Math::Vector3 Position{};
        Math::Quaternion Rotation{};
    };

    struct RigidBodyTransform
    {
        Math::Vector3 Position{};
        Math::Quaternion Rotation{};
    };
}
