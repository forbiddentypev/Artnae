#include <Artnae/Animation/TransformPlayer.hpp>

#include <cmath>

namespace Artnae::Animation
{
    bool TransformPlayer::Play(std::shared_ptr<const TransformClip> NewClip,
        Scene::SceneObjectId ObjectId, bool Loop, const Scene::Scene& Scene,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        Scene::SceneObjectDescriptor Descriptor;
        if (!NewClip || NewClip->GetKeyframes().empty() || ObjectId == 0 ||
            !Scene.GetObject(ObjectId, Descriptor))
        {
            ErrorMessage = "Animation requires a valid clip and scene object.";
            return false;
        }
        Clip = std::move(NewClip);
        Object = ObjectId;
        TimeSeconds = Clip->GetKeyframes().front().TimeSeconds;
        Looping = Loop;
        Playing = true;
        return true;
    }

    bool TransformPlayer::Update(Scene::Scene& Scene, double DeltaSeconds,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!Playing || !Clip)
        {
            ErrorMessage = "Transform player is not playing.";
            return false;
        }
        if (!std::isfinite(DeltaSeconds) || DeltaSeconds < 0.0 ||
            !std::isfinite(TimeSeconds + DeltaSeconds))
        {
            ErrorMessage = "Animation delta time must be finite and nonnegative.";
            return false;
        }
        TimeSeconds += DeltaSeconds;
        Scene::SceneTransform Transform;
        if (!Clip->Sample(TimeSeconds, Looping, Transform, ErrorMessage) ||
            !Scene.SetTransform(Object, Transform, ErrorMessage))
        {
            Stop();
            if (ErrorMessage.empty()) ErrorMessage = "Animation target scene object no longer exists.";
            return false;
        }
        if (!Looping && TimeSeconds >= Clip->GetKeyframes().back().TimeSeconds)
        {
            Playing = false;
        }
        return true;
    }

    void TransformPlayer::Stop() noexcept
    {
        Clip.reset();
        Object = 0;
        TimeSeconds = 0.0;
        Looping = false;
        Playing = false;
    }

    bool TransformPlayer::IsPlaying() const noexcept { return Playing; }
    double TransformPlayer::GetTimeSeconds() const noexcept { return TimeSeconds; }
}
