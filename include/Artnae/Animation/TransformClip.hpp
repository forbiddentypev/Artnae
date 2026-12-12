#pragma once

#include <Artnae/Scene/SceneObject.hpp>

#include <string>
#include <vector>

namespace Artnae::Animation
{
    struct TransformKeyframe
    {
        double TimeSeconds = 0.0;
        Scene::SceneTransform Transform;
    };

    class TransformClip
    {
    public:
        [[nodiscard]] bool SetKeyframes(std::vector<TransformKeyframe> Keyframes,
            std::string& ErrorMessage);
        [[nodiscard]] bool Sample(double TimeSeconds, bool Loop, Scene::SceneTransform& Result,
            std::string& ErrorMessage) const;
        [[nodiscard]] double GetDuration() const noexcept;
        [[nodiscard]] const std::vector<TransformKeyframe>& GetKeyframes() const noexcept;

    private:
        std::vector<TransformKeyframe> Keyframes;
    };
}
