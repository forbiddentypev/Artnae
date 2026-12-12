#pragma once

#include <Artnae/Platform/InputState.hpp>
#include <Artnae/UI/Layout.hpp>

namespace Artnae::UI
{
    class ButtonInteraction
    {
    public:
        void Update(Rect Bounds, const Platform::InputState& Input) noexcept;
        [[nodiscard]] bool IsHovered() const noexcept;
        [[nodiscard]] bool IsPressed() const noexcept;
        [[nodiscard]] bool WasClicked() const noexcept;

    private:
        bool Hovered = false;
        bool Pressed = false;
        bool Clicked = false;
        bool Captured = false;
    };
}
