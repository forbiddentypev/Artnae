#include <Artnae/Core/ApplicationRunner.hpp>

#include <Artnae/Core/Application.hpp>
#include <Artnae/Platform/Window.hpp>
#include <Artnae/Time/FrameTimer.hpp>

namespace Artnae::Core
{
    ApplicationRunResult ApplicationRunner::Run(Application& App, Platform::Window& Window) const
    {
        if (!App.OnInitialize())
        {
            return {ApplicationRunStatus::InitializationFailed, 0};
        }

        struct ShutdownGuard
        {
            Artnae::Core::Application& Instance;
            ~ShutdownGuard() { Instance.OnShutdown(); }
        } Guard{App};

        Time::FrameTimer Timer;
        std::size_t FrameCount = 0;
        while (Window.PollEvents())
        {
            App.OnUpdate(Timer.Tick());
            ++FrameCount;
        }

        return {ApplicationRunStatus::Completed, FrameCount};
    }
}
