#include <Artnae/Platform/EventQueue.hpp>

namespace Artnae::Platform
{
    EventQueue::EventQueue()
    {
        Events.reserve(32);
    }

    void EventQueue::Clear() noexcept
    {
        Events.clear();
    }

    void EventQueue::Push(Event NewEvent)
    {
        Events.push_back(NewEvent);
    }

    std::span<const Event> EventQueue::GetEvents() const noexcept
    {
        return Events;
    }
}
