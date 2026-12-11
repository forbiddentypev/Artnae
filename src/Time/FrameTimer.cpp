#include <Artnae/Time/FrameTimer.hpp>

namespace Artnae::Time
{
    FrameTimer::FrameTimer() noexcept
        : Previous(Clock::now())
    {
    }

    Duration FrameTimer::Tick() noexcept
    {
        const auto Now = Clock::now();
        const std::chrono::duration<double> Elapsed = Now - Previous;
        Previous = Now;
        return {Elapsed.count()};
    }

    void FrameTimer::Reset() noexcept
    {
        Previous = Clock::now();
    }
}
