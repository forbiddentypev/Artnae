#pragma once

#include <Artnae/Platform/InputState.hpp>

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Artnae::Platform
{
    class ActionMap
    {
    public:
        [[nodiscard]] bool BindKey(std::string Action, KeyCode Key, float Scale = 1.0F);
        [[nodiscard]] bool BindGamepadAxis(std::string Action, GamepadAxis Axis, float Scale = 1.0F,
            GamepadId Device = 0);
        [[nodiscard]] bool BindGamepadButton(std::string Action, GamepadButton Button, float Scale = 1.0F,
            GamepadId Device = 0);
        void Clear(std::string_view Action);
        void Clear() noexcept;
        [[nodiscard]] float GetValue(std::string_view Action, const InputState& Input) const;

    private:
        struct Binding
        {
            enum class Kind { Key, Axis, Button } Type = Kind::Key;
            KeyCode Key = KeyCode::Unknown;
            GamepadAxis Axis = GamepadAxis::LeftX;
            GamepadButton Button = GamepadButton::South;
            GamepadId Device = 0;
            float Scale = 1.0F;
        };
        std::unordered_map<std::string, std::vector<Binding>> Actions;
    };
}
