#pragma once

#include <Artnae/Platform/GamepadState.hpp>
#include <Artnae/Platform/KeyCode.hpp>

namespace Artnae::Platform
{
    enum class EventType
    {
        QuitRequested,
        WindowResized,
        KeyPressed,
        KeyReleased,
        MouseMoved,
        MouseButtonPressed,
        MouseButtonReleased,
        MouseWheel,
        GamepadConnected,
        GamepadDisconnected,
        GamepadAxisMoved,
        GamepadButtonPressed,
        GamepadButtonReleased
    };

    struct Event
    {
        EventType Type = EventType::QuitRequested;
        KeyCode Key = KeyCode::Unknown;
        MouseButton Button = MouseButton::Unknown;
        GamepadId Gamepad = 0;
        GamepadAxis Axis = GamepadAxis::LeftX;
        GamepadButton PadButton = GamepadButton::South;
        bool IsRepeat = false;
        float AxisValue = 0.0F;
        float X = 0.0F;
        float Y = 0.0F;
        float DeltaX = 0.0F;
        float DeltaY = 0.0F;
        int Width = 0;
        int Height = 0;
    };
}
