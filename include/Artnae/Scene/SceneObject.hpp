#pragma once

#include <Artnae/Math/Quaternion.hpp>
#include <Artnae/Math/Vector3.hpp>

#include <cstdint>
#include <string>

namespace Artnae::Scene
{
    using SceneObjectId = std::uint64_t;

    struct SceneTransform
    {
        Math::Vector3 Position{};
        Math::Quaternion Rotation{};
        Math::Vector3 Scale{1.0F, 1.0F, 1.0F};
    };

    struct SceneObjectDescription
    {
        std::string Name;
        SceneTransform Transform;
    };

    struct SceneObjectDescriptor
    {
        SceneObjectId Id = 0;
        std::string Name;
        SceneTransform Transform;
        SceneObjectId Parent = 0;
    };
}
