#include <Artnae/Platform/ActionMap.hpp>

#include <algorithm>
#include <cmath>

namespace Artnae::Platform
{
    namespace
    {
        bool IsValidScale(float Scale) noexcept { return std::isfinite(Scale) && Scale != 0.0F; }
    }

    bool ActionMap::BindKey(std::string Action, KeyCode Key, float Scale)
    {
        if (Action.empty() || Key == KeyCode::Unknown || Key >= KeyCode::Count || !IsValidScale(Scale)) return false;
        Binding Entry;
        Entry.Type = Binding::Kind::Key;
        Entry.Key = Key;
        Entry.Scale = Scale;
        Actions[std::move(Action)].push_back(Entry);
        return true;
    }

    bool ActionMap::BindGamepadAxis(std::string Action, GamepadAxis Axis, float Scale, GamepadId Device)
    {
        if (Action.empty() || Axis >= GamepadAxis::Count || !IsValidScale(Scale)) return false;
        Binding Entry;
        Entry.Type = Binding::Kind::Axis;
        Entry.Axis = Axis;
        Entry.Scale = Scale;
        Entry.Device = Device;
        Actions[std::move(Action)].push_back(Entry);
        return true;
    }

    bool ActionMap::BindGamepadButton(std::string Action, GamepadButton Button, float Scale, GamepadId Device)
    {
        if (Action.empty() || Button >= GamepadButton::Count || !IsValidScale(Scale)) return false;
        Binding Entry;
        Entry.Type = Binding::Kind::Button;
        Entry.Button = Button;
        Entry.Scale = Scale;
        Entry.Device = Device;
        Actions[std::move(Action)].push_back(Entry);
        return true;
    }

    void ActionMap::Clear(std::string_view Action)
    {
        Actions.erase(std::string(Action));
    }

    void ActionMap::Clear() noexcept
    {
        Actions.clear();
    }

    float ActionMap::GetValue(std::string_view Action, const InputState& Input) const
    {
        const auto Found = Actions.find(std::string(Action));
        if (Found == Actions.end()) return 0.0F;
        float Value = 0.0F;
        for (const Binding& Entry : Found->second)
        {
            if (Entry.Type == Binding::Kind::Key)
            {
                if (Input.IsKeyDown(Entry.Key)) Value += Entry.Scale;
            }
            else if (const GamepadState* Pad = Entry.Device == 0
                    ? (Input.GetGamepads().empty() ? nullptr : &Input.GetGamepads().front())
                    : Input.FindGamepad(Entry.Device))
            {
                if (Entry.Type == Binding::Kind::Axis) Value += Pad->GetAxis(Entry.Axis) * Entry.Scale;
                else if (Pad->IsButtonDown(Entry.Button)) Value += Entry.Scale;
            }
        }
        return std::clamp(Value, -1.0F, 1.0F);
    }
}
