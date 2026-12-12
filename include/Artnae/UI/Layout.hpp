#pragma once

#include <span>
#include <string>
#include <vector>

namespace Artnae::UI
{
    struct Rect
    {
        float X = 0.0F;
        float Y = 0.0F;
        float Width = 0.0F;
        float Height = 0.0F;
    };

    enum class StackDirection
    {
        Horizontal,
        Vertical
    };

    [[nodiscard]] bool ArrangeStack(Rect Bounds, std::span<const float> MainAxisExtents,
        StackDirection Direction, float Spacing, float Padding, std::vector<Rect>& Children,
        std::string& ErrorMessage);
}
