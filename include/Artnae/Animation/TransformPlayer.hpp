#pragma once

#include <Artnae/Animation/TransformClip.hpp>
#include <Artnae/Scene/Scene.hpp>

#include <memory>
#include <string>

namespace Artnae::Animation
{
    class TransformPlayer
    {
    public:
        [[nodiscard]] bool Play(std::shared_ptr<const TransformClip> Clip,
            Scene::SceneObjectId Object, bool Loop, const Scene::Scene& Scene,
            std::string& ErrorMessage);
        [[nodiscard]] bool Update(Scene::Scene& Scene, double DeltaSeconds,
            std::string& ErrorMessage);
        void Stop() noexcept;
        [[nodiscard]] bool IsPlaying() const noexcept;
        [[nodiscard]] double GetTimeSeconds() const noexcept;

    private:
        std::shared_ptr<const TransformClip> Clip;
        Scene::SceneObjectId Object = 0;
        double TimeSeconds = 0.0;
        bool Looping = false;
        bool Playing = false;
    };
}
