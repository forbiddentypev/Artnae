#pragma once

#include <array>
#include <cstddef>

namespace Artnae::Math
{
    // Column-major storage; matrices use column vectors and compose right to left.
    struct Matrix4
    {
        std::array<float, 16> Elements{
            1.0F, 0.0F, 0.0F, 0.0F,
            0.0F, 1.0F, 0.0F, 0.0F,
            0.0F, 0.0F, 1.0F, 0.0F,
            0.0F, 0.0F, 0.0F, 1.0F};

        [[nodiscard]] float At(std::size_t Row, std::size_t Column) const;
        float& At(std::size_t Row, std::size_t Column);
    };
}
