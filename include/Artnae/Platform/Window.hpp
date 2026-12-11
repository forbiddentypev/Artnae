#pragma once

namespace Artnae::Platform
{
    // Implemented by a platform backend. Window must outlive ApplicationRunner::Run.
    class Window
    {
    public:
        virtual ~Window() = default;

        // Processes pending native events and returns whether the window remains open.
        [[nodiscard]] virtual bool PollEvents() = 0;
    };
}
