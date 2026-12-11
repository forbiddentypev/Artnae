#include <Artnae/Core/ApplicationRunner.hpp>

#include <Artnae/Core/Application.hpp>
#include <Artnae/Platform/Window.hpp>
#include <Artnae/Time/FrameTimer.hpp>

#include <chrono>
#include <cmath>
#include <thread>

namespace Artnae::Core
{
    ApplicationRunResult ApplicationRunner::Run(
        Application& App,
        Platform::Window& Window,
        const ApplicationRunSettings& Settings) const
    {
        if (!std::isfinite(Settings.TargetFrameRate) || Settings.TargetFrameRate < 0.0)
        {
            return {ApplicationRunStatus::InvalidSettings, 0};
        }

        using Clock = std::chrono::steady_clock;
        Clock::duration TargetFramePeriod{};
        if (Settings.TargetFrameRate > 0.0)
        {
            const std::chrono::duration<double> FramePeriod(1.0 / Settings.TargetFrameRate);
            const auto MaximumSleep = std::chrono::duration<double>(Clock::time_point::max() - Clock::now());
            if (!std::isfinite(FramePeriod.count()) || FramePeriod > MaximumSleep)
            {
                return {ApplicationRunStatus::InvalidSettings, 0};
            }
            TargetFramePeriod = std::chrono::duration_cast<Clock::duration>(FramePeriod);
        }
        if (!Window.IsOpen())
        {
            return {ApplicationRunStatus::WindowUnavailable, 0};
        }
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
        Platform::EventQueue Events;
        while (true)
        {
            const auto FrameStart = Clock::now();
            const bool WindowIsOpen = Window.PollEvents(Events);
            if (!WindowIsOpen && Events.GetEvents().empty())
            {
                break;
            }

            const ApplicationFrame Frame{Timer.Tick(), Events.GetEvents(), Window.GetInputState()};
            App.OnUpdate(Frame);
            ++FrameCount;
            if (!WindowIsOpen)
            {
                break;
            }
            if (TargetFramePeriod > Clock::duration::zero())
            {
                std::this_thread::sleep_until(FrameStart + TargetFramePeriod);
            }
        }

        return {ApplicationRunStatus::Completed, FrameCount};
    }
}
