#pragma once

#include <cstddef>

namespace Artnae::Core
{
    class Application;
}

namespace Artnae::Platform
{
    class Window;
}

namespace Artnae::Core
{
    enum class ApplicationRunStatus
    {
        Completed,
        WindowUnavailable,
        InitializationFailed,
        InvalidSettings
    };

    struct ApplicationRunSettings
    {
        // Set to zero when the application presents with its own frame pacing.
        double TargetFrameRate = 60.0;
    };

    struct ApplicationRunResult
    {
        ApplicationRunStatus Status = ApplicationRunStatus::Completed;
        std::size_t FrameCount = 0;
    };

    class ApplicationRunner
    {
    public:
        [[nodiscard]] ApplicationRunResult Run(
            Application& Application,
            Platform::Window& Window,
            const ApplicationRunSettings& Settings = {}) const;
    };
}
