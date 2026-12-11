#include <Artnae/Core/Application.hpp>
#include <Artnae/Core/ApplicationRunner.hpp>
#include <Artnae/Platform/Window.hpp>
#include <Artnae/Time/FixedStepScheduler.hpp>
#include <Artnae/Time/FrameTimer.hpp>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace
{
    int Failures = 0;

    void Check(bool Condition, std::string_view Message)
    {
        if (!Condition)
        {
            std::cerr << "FAIL: " << Message << '\n';
            ++Failures;
        }
    }

    class TestWindow final : public Artnae::Platform::Window
    {
    public:
        explicit TestWindow(std::size_t FramesToRun)
            : FramesToRun(FramesToRun)
        {
        }

        bool PollEvents() override
        {
            return PollCount++ < FramesToRun;
        }

    private:
        std::size_t FramesToRun;
        std::size_t PollCount = 0;
    };

    class TestApplication final : public Artnae::Core::Application
    {
    public:
        bool OnInitialize() override
        {
            ++InitializeCount;
            return InitializeResult;
        }

        void OnUpdate(Artnae::Time::Duration FrameDuration) override
        {
            Check(std::isfinite(FrameDuration.Seconds) && FrameDuration.Seconds >= 0.0,
                "application receives a finite, non-negative frame duration");
            ++UpdateCount;
        }

        void OnShutdown() noexcept override
        {
            ++ShutdownCount;
        }

        bool InitializeResult = true;
        int InitializeCount = 0;
        int UpdateCount = 0;
        int ShutdownCount = 0;
    };

    void TestFrameTimer()
    {
        Artnae::Time::FrameTimer Timer;
        const auto FirstTick = Timer.Tick();
        const auto SecondTick = Timer.Tick();
        Check(std::isfinite(FirstTick.Seconds) && FirstTick.Seconds >= 0.0,
            "frame timer returns finite non-negative elapsed time");
        Check(std::isfinite(SecondTick.Seconds) && SecondTick.Seconds >= 0.0,
            "frame timer remains usable after a tick");
    }

    void TestFixedStepScheduler()
    {
        Artnae::Time::FixedStepScheduler Scheduler(0.01, 8);
        const auto First = Scheduler.Advance(0.025);
        Check(First.StepCount == 2, "scheduler produces all complete fixed steps");
        Check(std::abs(First.InterpolationAlpha - 0.5) < 1e-9,
            "scheduler reports the fractional remainder for interpolation");
        Check(First.DroppedDuration == 0.0, "scheduler retains time below the step limit");

        const auto Capped = Scheduler.Advance(1.0);
        Check(Capped.StepCount == 8, "scheduler caps work per frame");
        Check(Capped.DroppedDuration > 0.9, "scheduler reports discarded catch-up time");
        Check(Capped.InterpolationAlpha >= 0.0 && Capped.InterpolationAlpha < 1.0,
            "interpolation alpha remains in the half-open unit interval");

        Scheduler.Reset();
        Check(Scheduler.GetAccumulatedDuration() == 0.0, "reset clears accumulated time");

        Artnae::Time::FixedStepScheduler ExtremeScheduler(1e-308, 8);
        const auto Extreme = ExtremeScheduler.Advance(1e308);
        Check(Extreme.StepCount == 8 && std::isfinite(Extreme.DroppedDuration),
            "scheduler remains finite when the frame contains an unrepresentable step count");
        Check(std::isfinite(Extreme.InterpolationAlpha) && Extreme.InterpolationAlpha >= 0.0 &&
                Extreme.InterpolationAlpha < 1.0,
            "extreme frame durations preserve a valid interpolation alpha");
    }

    template <typename Function>
    void CheckThrows(Function&& Operation, std::string_view Message)
    {
        try
        {
            Operation();
            Check(false, Message);
        }
        catch (const std::invalid_argument&)
        {
        }
    }

    void TestFixedStepValidation()
    {
        CheckThrows([] { Artnae::Time::FixedStepScheduler Scheduler(0.0, 1); },
            "scheduler rejects a zero step duration");
        CheckThrows([] { Artnae::Time::FixedStepScheduler Scheduler(-0.01, 1); },
            "scheduler rejects a negative step duration");
        CheckThrows([] { Artnae::Time::FixedStepScheduler Scheduler(0.01, 0); },
            "scheduler rejects a zero step limit");

        Artnae::Time::FixedStepScheduler Scheduler(0.01, 4);
        CheckThrows([&Scheduler] { (void)Scheduler.Advance(-0.1); },
            "scheduler rejects negative frame duration");
        CheckThrows([&Scheduler] { (void)Scheduler.Advance(std::numeric_limits<double>::infinity()); },
            "scheduler rejects non-finite frame duration");
    }

    void TestApplicationRunner()
    {
        TestApplication Application;
        TestWindow Window(3);
        const auto Result = Artnae::Core::ApplicationRunner{}.Run(Application, Window);
        Check(Result.Status == Artnae::Core::ApplicationRunStatus::Completed,
            "runner reports normal window closure");
        Check(Result.FrameCount == 3 && Application.UpdateCount == 3,
            "runner updates once per open-window frame");
        Check(Application.InitializeCount == 1 && Application.ShutdownCount == 1,
            "runner pairs successful initialization with shutdown");

        TestApplication FailedApplication;
        FailedApplication.InitializeResult = false;
        TestWindow UnusedWindow(1);
        const auto FailedResult = Artnae::Core::ApplicationRunner{}.Run(FailedApplication, UnusedWindow);
        Check(FailedResult.Status == Artnae::Core::ApplicationRunStatus::InitializationFailed,
            "runner reports initialization failure");
        Check(FailedApplication.UpdateCount == 0 && FailedApplication.ShutdownCount == 0,
            "runner does not update or shut down an application that failed to initialize");
    }
}

int main()
{
    TestFrameTimer();
    TestFixedStepScheduler();
    TestFixedStepValidation();
    TestApplicationRunner();

    if (Failures != 0)
    {
        std::cerr << Failures << " test assertion(s) failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "All Artnae tests passed.\n";
    return EXIT_SUCCESS;
}
