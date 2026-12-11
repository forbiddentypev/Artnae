#pragma once

#include <string>

namespace Artnae::Platform
{
    struct WindowSize
    {
        int Width = 0;
        int Height = 0;
    };

    struct WindowDescription
    {
        std::string Title = "Artnae";
        int Width = 1280;
        int Height = 720;
        bool Resizable = true;
        bool HighPixelDensity = true;
        bool GraphicsSurface = false;
    };
}
