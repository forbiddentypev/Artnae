#pragma once

#include <chrono>

#include <Artnae/Time/Duration.hpp>

namespace Artnae::Time
{
    class FrameTimer
    {
    public:
        FrameTimer() noexcept;

        [[nodiscard]] Duration Tick() noexcept;
        void Reset() noexcept;

    private:
        using Clock = std::chrono::steady_clock;
        Clock::time_point Previous;
    };
}
