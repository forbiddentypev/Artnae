#pragma once

#include <Artnae/Math/Vector3.hpp>
#include <Artnae/Renderer/Color.hpp>

#include <array>

namespace Artnae::Renderer
{
    struct Vertex
    {
        Math::Vector3 Position;
        Color Tint;
        std::array<float, 2> TextureCoordinates{};
    };
}
