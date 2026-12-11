#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <vector>

#include <Artnae/Platform/GamepadState.hpp>
#include <Artnae/Platform/KeyCode.hpp>

namespace Artnae::Platform
{
    class Window;

    class InputState
    {
    public:
        [[nodiscard]] bool IsKeyDown(KeyCode Key) const noexcept;
        [[nodiscard]] bool WasKeyPressed(KeyCode Key) const noexcept;
        [[nodiscard]] bool WasKeyReleased(KeyCode Key) const noexcept;
        [[nodiscard]] bool IsMouseButtonDown(MouseButton Button) const noexcept;
        [[nodiscard]] bool WasMouseButtonPressed(MouseButton Button) const noexcept;
        [[nodiscard]] bool WasMouseButtonReleased(MouseButton Button) const noexcept;
        [[nodiscard]] float GetMouseX() const noexcept;
        [[nodiscard]] float GetMouseY() const noexcept;
        [[nodiscard]] float GetMouseDeltaX() const noexcept;
        [[nodiscard]] float GetMouseDeltaY() const noexcept;
        // The span and returned pointers remain valid until the next event poll or window close.
        [[nodiscard]] std::span<const GamepadState> GetGamepads() const noexcept;
        [[nodiscard]] const GamepadState* FindGamepad(GamepadId Id) const noexcept;

    private:
        friend class Window;

        static constexpr std::size_t KeyCount = static_cast<std::size_t>(KeyCode::Count);
        static constexpr std::size_t ButtonCount = static_cast<std::size_t>(MouseButton::Count);

        [[nodiscard]] GamepadState* FindGamepad(GamepadId Id) noexcept;
        void ConnectGamepad(GamepadId Id);
        void DisconnectGamepad(GamepadId Id) noexcept;
        void SetGamepadAxis(GamepadId Id, GamepadAxis Axis, float Value) noexcept;
        void SetGamepadButton(GamepadId Id, GamepadButton Button, bool IsDown) noexcept;
        void BeginFrame() noexcept;
        void SetKey(KeyCode Key, bool IsDown) noexcept;
        void SetMouseButton(MouseButton Button, bool IsDown) noexcept;
        void MoveMouse(float X, float Y, float DeltaX, float DeltaY) noexcept;
        void Clear() noexcept;

        std::array<bool, KeyCount> Keys{};
        std::array<bool, KeyCount> PressedKeys{};
        std::array<bool, KeyCount> ReleasedKeys{};
        std::array<bool, ButtonCount> MouseButtons{};
        std::array<bool, ButtonCount> PressedMouseButtons{};
        std::array<bool, ButtonCount> ReleasedMouseButtons{};
        float MouseX = 0.0F;
        float MouseY = 0.0F;
        float MouseDeltaX = 0.0F;
        float MouseDeltaY = 0.0F;
        std::vector<GamepadState> Gamepads;
    };
}
