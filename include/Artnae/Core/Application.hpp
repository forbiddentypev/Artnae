#pragma once

#include <Artnae/Time/Duration.hpp>

namespace Artnae::Core
{
    class Application
    {
    public:
        virtual ~Application() = default;

        [[nodiscard]] virtual bool OnInitialize() = 0;
        virtual void OnUpdate(Time::Duration FrameDuration) = 0;
        virtual void OnShutdown() noexcept = 0;
    };
}
