#pragma once

#include <span>
#include <vector>

#include <Artnae/Platform/Event.hpp>

namespace Artnae::Platform
{
    class EventQueue
    {
    public:
        EventQueue();

        void Clear() noexcept;
        void Push(Event NewEvent);
        [[nodiscard]] std::span<const Event> GetEvents() const noexcept;

    private:
        std::vector<Event> Events;
    };
}
