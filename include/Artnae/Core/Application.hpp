#pragma once

#include <span>

#include <Artnae/Platform/Event.hpp>
#include <Artnae/Platform/InputState.hpp>
#include <Artnae/Time/Duration.hpp>

namespace Artnae::Core
{
    struct ApplicationFrame
    {
        Time::Duration FrameDuration;
        std::span<const Platform::Event> Events;
        const Platform::InputState& Input;
    };

    class Application
    {
    public:
        virtual ~Application() = default;

        [[nodiscard]] virtual bool OnInitialize() = 0;
        virtual void OnUpdate(const ApplicationFrame& Frame) = 0;
        virtual void OnShutdown() noexcept = 0;
    };
}
