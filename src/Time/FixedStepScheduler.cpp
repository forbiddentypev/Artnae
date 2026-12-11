#include <Artnae/Time/FixedStepScheduler.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Artnae::Time
{
    FixedStepScheduler::FixedStepScheduler(double StepDuration, std::size_t MaxStepsPerAdvance)
        : StepDuration(StepDuration)
        , MaxStepsPerAdvance(MaxStepsPerAdvance)
    {
        if (!std::isfinite(StepDuration) || StepDuration <= 0.0)
        {
            throw std::invalid_argument("Fixed step duration must be finite and greater than zero.");
        }
        if (MaxStepsPerAdvance == 0)
        {
            throw std::invalid_argument("Maximum steps per advance must be greater than zero.");
        }
    }

    FixedStepPlan FixedStepScheduler::Advance(double FrameDuration)
    {
        if (!std::isfinite(FrameDuration) || FrameDuration < 0.0)
        {
            throw std::invalid_argument("Frame duration must be finite and non-negative.");
        }

        if (FrameDuration > std::numeric_limits<double>::max() - AccumulatedDuration)
        {
            throw std::overflow_error("Accumulated frame duration overflowed.");
        }
        AccumulatedDuration += FrameDuration;

        const double AvailableSteps = std::floor(AccumulatedDuration / StepDuration);
        const double StepLimit = static_cast<double>(MaxStepsPerAdvance);
        if (!std::isfinite(AvailableSteps) || AvailableSteps >= StepLimit)
        {
            const double StepRemainder = std::fmod(AccumulatedDuration, StepDuration);
            const double ExecutedDuration = StepLimit * StepDuration;
            const double DroppedDuration = std::max(0.0, AccumulatedDuration - ExecutedDuration - StepRemainder);
            AccumulatedDuration = StepRemainder;
            return {MaxStepsPerAdvance, StepDuration, AccumulatedDuration / StepDuration, DroppedDuration};
        }

        const auto StepCount = static_cast<std::size_t>(AvailableSteps);
        AccumulatedDuration = std::fmod(AccumulatedDuration, StepDuration);

        return {
            StepCount,
            StepDuration,
            AccumulatedDuration / StepDuration,
            0.0};
    }

    void FixedStepScheduler::Reset() noexcept
    {
        AccumulatedDuration = 0.0;
    }

    double FixedStepScheduler::GetStepDuration() const noexcept
    {
        return StepDuration;
    }

    double FixedStepScheduler::GetAccumulatedDuration() const noexcept
    {
        return AccumulatedDuration;
    }
}
