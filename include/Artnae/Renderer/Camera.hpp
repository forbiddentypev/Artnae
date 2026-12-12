#pragma once

#include <Artnae/Math/Functions.hpp>

#include <string>

namespace Artnae::Renderer
{
    struct PerspectiveCamera
    {
        Math::Vector3 Position{0.0F, 0.0F, 5.0F};
        Math::Vector3 Target{};
        Math::Vector3 Up{0.0F, 1.0F, 0.0F};
        float VerticalFieldOfViewRadians = 1.04719755F;
        float AspectRatio = 16.0F / 9.0F;
        float NearPlane = 0.1F;
        float FarPlane = 1000.0F;

        [[nodiscard]] bool GetViewProjection(Math::Matrix4& Result, std::string& ErrorMessage) const;
    };
}
