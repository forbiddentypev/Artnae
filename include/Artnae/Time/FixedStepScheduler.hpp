#pragma once

#include <cstddef>

namespace Artnae::Time
{
    struct FixedStepPlan
    {
        std::size_t StepCount = 0;
        double StepDuration = 0.0;
        double InterpolationAlpha = 0.0;
        double DroppedDuration = 0.0;
    };

    class FixedStepScheduler
    {
    public:
        FixedStepScheduler(double StepDuration, std::size_t MaxStepsPerAdvance);

        [[nodiscard]] FixedStepPlan Advance(double FrameDuration);
        void Reset() noexcept;

        [[nodiscard]] double GetStepDuration() const noexcept;
        [[nodiscard]] double GetAccumulatedDuration() const noexcept;

    private:
        double StepDuration;
        std::size_t MaxStepsPerAdvance;
        double AccumulatedDuration = 0.0;
    };
}
