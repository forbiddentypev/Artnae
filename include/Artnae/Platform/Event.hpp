#pragma once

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
        MouseWheel
    };

    struct Event
    {
        EventType Type = EventType::QuitRequested;
        KeyCode Key = KeyCode::Unknown;
        MouseButton Button = MouseButton::Unknown;
        bool IsRepeat = false;
        float X = 0.0F;
        float Y = 0.0F;
        float DeltaX = 0.0F;
        float DeltaY = 0.0F;
        int Width = 0;
        int Height = 0;
    };
}
