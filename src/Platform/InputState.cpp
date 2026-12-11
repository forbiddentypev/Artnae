#include <Artnae/Platform/InputState.hpp>

#include <algorithm>
#include <type_traits>

namespace Artnae::Platform
{
    namespace
    {
        template <typename Enum, std::size_t Size>
        std::size_t GetIndex(Enum Value) noexcept
        {
            using Underlying = std::underlying_type_t<Enum>;
            const auto Index = static_cast<std::size_t>(static_cast<Underlying>(Value));
            return Index < Size ? Index : Size;
        }
    }

    float GamepadState::GetAxis(GamepadAxis Axis) const noexcept
    {
        const auto Index = GetIndex<GamepadAxis, Axes.size()>(Axis);
        return Index < Axes.size() ? Axes[Index] : 0.0F;
    }

    bool GamepadState::IsButtonDown(GamepadButton Button) const noexcept
    {
        const auto Index = GetIndex<GamepadButton, Buttons.size()>(Button);
        return Index < Buttons.size() && Buttons[Index];
    }

    bool GamepadState::WasButtonPressed(GamepadButton Button) const noexcept
    {
        const auto Index = GetIndex<GamepadButton, PressedButtons.size()>(Button);
        return Index < PressedButtons.size() && PressedButtons[Index];
    }

    bool GamepadState::WasButtonReleased(GamepadButton Button) const noexcept
    {
        const auto Index = GetIndex<GamepadButton, ReleasedButtons.size()>(Button);
        return Index < ReleasedButtons.size() && ReleasedButtons[Index];
    }

    void GamepadState::BeginFrame() noexcept
    {
        PressedButtons.fill(false);
        ReleasedButtons.fill(false);
    }

    void GamepadState::SetAxis(GamepadAxis Axis, float Value) noexcept
    {
        const auto Index = GetIndex<GamepadAxis, Axes.size()>(Axis);
        if (Index < Axes.size())
        {
            Axes[Index] = Value;
        }
    }

    void GamepadState::SetButton(GamepadButton Button, bool IsDown) noexcept
    {
        const auto Index = GetIndex<GamepadButton, Buttons.size()>(Button);
        if (Index < Buttons.size() && Buttons[Index] != IsDown)
        {
            Buttons[Index] = IsDown;
            (IsDown ? PressedButtons : ReleasedButtons)[Index] = true;
        }
    }

    bool InputState::IsKeyDown(KeyCode Key) const noexcept
    {
        const auto Index = GetIndex<KeyCode, KeyCount>(Key);
        return Index < KeyCount && Keys[Index];
    }

    bool InputState::WasKeyPressed(KeyCode Key) const noexcept
    {
        const auto Index = GetIndex<KeyCode, KeyCount>(Key);
        return Index < KeyCount && PressedKeys[Index];
    }

    bool InputState::WasKeyReleased(KeyCode Key) const noexcept
    {
        const auto Index = GetIndex<KeyCode, KeyCount>(Key);
        return Index < KeyCount && ReleasedKeys[Index];
    }

    bool InputState::IsMouseButtonDown(MouseButton Button) const noexcept
    {
        const auto Index = GetIndex<MouseButton, ButtonCount>(Button);
        return Index < ButtonCount && MouseButtons[Index];
    }

    bool InputState::WasMouseButtonPressed(MouseButton Button) const noexcept
    {
        const auto Index = GetIndex<MouseButton, ButtonCount>(Button);
        return Index < ButtonCount && PressedMouseButtons[Index];
    }

    bool InputState::WasMouseButtonReleased(MouseButton Button) const noexcept
    {
        const auto Index = GetIndex<MouseButton, ButtonCount>(Button);
        return Index < ButtonCount && ReleasedMouseButtons[Index];
    }

    float InputState::GetMouseX() const noexcept { return MouseX; }
    float InputState::GetMouseY() const noexcept { return MouseY; }
    float InputState::GetMouseDeltaX() const noexcept { return MouseDeltaX; }
    float InputState::GetMouseDeltaY() const noexcept { return MouseDeltaY; }

    std::span<const GamepadState> InputState::GetGamepads() const noexcept
    {
        return Gamepads;
    }

    const GamepadState* InputState::FindGamepad(GamepadId Id) const noexcept
    {
        const auto Gamepad = std::find_if(Gamepads.begin(), Gamepads.end(), [Id](const auto& Entry)
        {
            return Entry.Id == Id;
        });
        return Gamepad == Gamepads.end() ? nullptr : &*Gamepad;
    }

    GamepadState* InputState::FindGamepad(GamepadId Id) noexcept
    {
        const auto Gamepad = std::find_if(Gamepads.begin(), Gamepads.end(), [Id](const auto& Entry)
        {
            return Entry.Id == Id;
        });
        return Gamepad == Gamepads.end() ? nullptr : &*Gamepad;
    }

    void InputState::ConnectGamepad(GamepadId Id)
    {
        if (FindGamepad(Id) == nullptr)
        {
            Gamepads.push_back({.Id = Id});
        }
    }

    void InputState::DisconnectGamepad(GamepadId Id) noexcept
    {
        std::erase_if(Gamepads, [Id](const auto& Entry) { return Entry.Id == Id; });
    }

    void InputState::SetGamepadAxis(GamepadId Id, GamepadAxis Axis, float Value) noexcept
    {
        if (auto* Gamepad = FindGamepad(Id))
        {
            Gamepad->SetAxis(Axis, Value);
        }
    }

    void InputState::SetGamepadButton(GamepadId Id, GamepadButton Button, bool IsDown) noexcept
    {
        if (auto* Gamepad = FindGamepad(Id))
        {
            Gamepad->SetButton(Button, IsDown);
        }
    }

    void InputState::BeginFrame() noexcept
    {
        PressedKeys.fill(false);
        ReleasedKeys.fill(false);
        PressedMouseButtons.fill(false);
        ReleasedMouseButtons.fill(false);
        MouseDeltaX = 0.0F;
        MouseDeltaY = 0.0F;
        for (auto& Gamepad : Gamepads)
        {
            Gamepad.BeginFrame();
        }
    }

    void InputState::SetKey(KeyCode Key, bool IsDown) noexcept
    {
        const auto Index = GetIndex<KeyCode, KeyCount>(Key);
        if (Index == 0 || Index >= KeyCount)
        {
            return;
        }
        if (Keys[Index] != IsDown)
        {
            Keys[Index] = IsDown;
            (IsDown ? PressedKeys : ReleasedKeys)[Index] = true;
        }
    }

    void InputState::SetMouseButton(MouseButton Button, bool IsDown) noexcept
    {
        const auto Index = GetIndex<MouseButton, ButtonCount>(Button);
        if (Index == 0 || Index >= ButtonCount)
        {
            return;
        }
        if (MouseButtons[Index] != IsDown)
        {
            MouseButtons[Index] = IsDown;
            (IsDown ? PressedMouseButtons : ReleasedMouseButtons)[Index] = true;
        }
    }

    void InputState::MoveMouse(float X, float Y, float DeltaX, float DeltaY) noexcept
    {
        MouseX = X;
        MouseY = Y;
        MouseDeltaX += DeltaX;
        MouseDeltaY += DeltaY;
    }

    void InputState::Clear() noexcept
    {
        for (std::size_t Index = 0; Index < KeyCount; ++Index)
        {
            if (Keys[Index])
            {
                Keys[Index] = false;
                ReleasedKeys[Index] = true;
            }
        }
        for (std::size_t Index = 0; Index < ButtonCount; ++Index)
        {
            if (MouseButtons[Index])
            {
                MouseButtons[Index] = false;
                ReleasedMouseButtons[Index] = true;
            }
        }
    }
}
