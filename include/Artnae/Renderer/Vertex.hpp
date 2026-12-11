#pragma once

#include <Artnae/Math/Vector3.hpp>
#include <Artnae/Renderer/Color.hpp>

namespace Artnae::Renderer
{
    struct Vertex
    {
        Math::Vector3 Position;
        Color Tint;
    };
}
