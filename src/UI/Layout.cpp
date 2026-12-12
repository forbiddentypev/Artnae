#include <Artnae/UI/Layout.hpp>

#include <cmath>

namespace Artnae::UI
{
    bool ArrangeStack(Rect Bounds, std::span<const float> MainAxisExtents,
        StackDirection Direction, float Spacing, float Padding, std::vector<Rect>& Children,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        Children.clear();
        if (!std::isfinite(Bounds.X) || !std::isfinite(Bounds.Y) || !std::isfinite(Bounds.Width) ||
            !std::isfinite(Bounds.Height) || Bounds.Width < 0.0F || Bounds.Height < 0.0F ||
            !std::isfinite(Spacing) || Spacing < 0.0F || !std::isfinite(Padding) || Padding < 0.0F ||
            (Direction != StackDirection::Horizontal && Direction != StackDirection::Vertical))
        {
            ErrorMessage = "Stack layout bounds, spacing, padding, or direction are invalid.";
            return false;
        }
        float TotalExtent = 0.0F;
        for (const float Extent : MainAxisExtents)
        {
            if (!std::isfinite(Extent) || Extent < 0.0F)
            {
                ErrorMessage = "Stack child extents must be finite and nonnegative.";
                return false;
            }
            TotalExtent += Extent;
        }
        const float MainSize = Direction == StackDirection::Horizontal ? Bounds.Width : Bounds.Height;
        const float CrossSize = Direction == StackDirection::Horizontal ? Bounds.Height : Bounds.Width;
        const float Available = MainSize - 2.0F * Padding -
            (MainAxisExtents.empty() ? 0.0F : Spacing * static_cast<float>(MainAxisExtents.size() - 1));
        if (!std::isfinite(TotalExtent) || Available < 0.0F || CrossSize < 2.0F * Padding ||
            TotalExtent > Available)
        {
            ErrorMessage = "Stack children do not fit inside the padded bounds.";
            return false;
        }
        Children.reserve(MainAxisExtents.size());
        float Cursor = (Direction == StackDirection::Horizontal ? Bounds.X : Bounds.Y) + Padding;
        for (const float Extent : MainAxisExtents)
        {
            if (Direction == StackDirection::Horizontal)
            {
                Children.push_back({Cursor, Bounds.Y + Padding, Extent, CrossSize - 2.0F * Padding});
            }
            else
            {
                Children.push_back({Bounds.X + Padding, Cursor, CrossSize - 2.0F * Padding, Extent});
            }
            Cursor += Extent + Spacing;
        }
        return true;
    }
}
