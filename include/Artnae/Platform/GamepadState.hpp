#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace Artnae::Platform
{
    using GamepadId = std::uint32_t;

    enum class GamepadAxis : std::uint8_t
    {
        LeftX,
        LeftY,
        RightX,
        RightY,
        LeftTrigger,
        RightTrigger,
        Count
    };

    enum class GamepadButton : std::uint8_t
    {
        South,
        East,
        West,
        North,
        Back,
        Guide,
        Start,
        LeftStick,
        RightStick,
        LeftShoulder,
        RightShoulder,
        DPadUp,
        DPadDown,
        DPadLeft,
        DPadRight,
        Count
    };

    struct GamepadState
    {
        GamepadId Id = 0;
        std::array<float, static_cast<std::size_t>(GamepadAxis::Count)> Axes{};
        std::array<bool, static_cast<std::size_t>(GamepadButton::Count)> Buttons{};
        std::array<bool, static_cast<std::size_t>(GamepadButton::Count)> PressedButtons{};
        std::array<bool, static_cast<std::size_t>(GamepadButton::Count)> ReleasedButtons{};

        [[nodiscard]] float GetAxis(GamepadAxis Axis) const noexcept;
        [[nodiscard]] bool IsButtonDown(GamepadButton Button) const noexcept;
        [[nodiscard]] bool WasButtonPressed(GamepadButton Button) const noexcept;
        [[nodiscard]] bool WasButtonReleased(GamepadButton Button) const noexcept;

    private:
        friend class InputState;
        void BeginFrame() noexcept;
        void SetAxis(GamepadAxis Axis, float Value) noexcept;
        void SetButton(GamepadButton Button, bool IsDown) noexcept;
    };
}
