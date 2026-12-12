#include <Artnae/UI/ButtonInteraction.hpp>

#include <cmath>

namespace Artnae::UI
{
    void ButtonInteraction::Update(Rect Bounds, const Platform::InputState& Input) noexcept
    {
        const float X = Input.GetMouseX();
        const float Y = Input.GetMouseY();
        Hovered = std::isfinite(Bounds.X) && std::isfinite(Bounds.Y) &&
            std::isfinite(Bounds.Width) && std::isfinite(Bounds.Height) &&
            Bounds.Width >= 0.0F && Bounds.Height >= 0.0F && X >= Bounds.X && Y >= Bounds.Y &&
            X < Bounds.X + Bounds.Width && Y < Bounds.Y + Bounds.Height;
        Clicked = false;
        if (Input.WasMouseButtonPressed(Platform::MouseButton::Left) && Hovered)
        {
            Captured = true;
        }
        Pressed = Captured && Input.IsMouseButtonDown(Platform::MouseButton::Left);
        if (Captured && Input.WasMouseButtonReleased(Platform::MouseButton::Left))
        {
            Clicked = Hovered;
            Captured = false;
            Pressed = false;
        }
    }

    bool ButtonInteraction::IsHovered() const noexcept { return Hovered; }
    bool ButtonInteraction::IsPressed() const noexcept { return Pressed; }
    bool ButtonInteraction::WasClicked() const noexcept { return Clicked; }
}
