#include <Artnae/Animation/TransformClip.hpp>

#include <Artnae/Math/Functions.hpp>

#include <algorithm>
#include <cmath>

namespace Artnae::Animation
{
    namespace
    {
        bool IsFinite(const Math::Vector3& Value) noexcept
        {
            return std::isfinite(Value.X) && std::isfinite(Value.Y) && std::isfinite(Value.Z);
        }

        bool IsValid(const Scene::SceneTransform& Value) noexcept
        {
            const auto& Q = Value.Rotation;
            const float QLengthSquared = Q.X * Q.X + Q.Y * Q.Y + Q.Z * Q.Z + Q.W * Q.W;
            return IsFinite(Value.Position) && IsFinite(Value.Scale) && std::isfinite(QLengthSquared) &&
                QLengthSquared > 1.0e-12F;
        }

        Math::Quaternion Slerp(Math::Quaternion A, Math::Quaternion B, float T)
        {
            A = Math::Normalize(A);
            B = Math::Normalize(B);
            float Dot = A.X * B.X + A.Y * B.Y + A.Z * B.Z + A.W * B.W;
            if (Dot < 0.0F)
            {
                Dot = -Dot;
                B = {-B.X, -B.Y, -B.Z, -B.W};
            }
            if (Dot > 0.9995F)
            {
                return Math::Normalize({A.X + T * (B.X - A.X), A.Y + T * (B.Y - A.Y),
                    A.Z + T * (B.Z - A.Z), A.W + T * (B.W - A.W)});
            }
            const float Angle = std::acos(std::clamp(Dot, -1.0F, 1.0F));
            const float Sine = std::sin(Angle);
            const float WeightA = std::sin((1.0F - T) * Angle) / Sine;
            const float WeightB = std::sin(T * Angle) / Sine;
            return Math::Normalize({WeightA * A.X + WeightB * B.X, WeightA * A.Y + WeightB * B.Y,
                WeightA * A.Z + WeightB * B.Z, WeightA * A.W + WeightB * B.W});
        }
    }

    bool TransformClip::SetKeyframes(std::vector<TransformKeyframe> NewKeyframes,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (NewKeyframes.empty())
        {
            ErrorMessage = "Transform clips require at least one keyframe.";
            return false;
        }
        double PreviousTime = -1.0;
        for (const auto& Keyframe : NewKeyframes)
        {
            if (!std::isfinite(Keyframe.TimeSeconds) || Keyframe.TimeSeconds < 0.0 ||
                Keyframe.TimeSeconds <= PreviousTime || !IsValid(Keyframe.Transform))
            {
                ErrorMessage = "Transform clip keyframes must have increasing nonnegative times and valid transforms.";
                return false;
            }
            PreviousTime = Keyframe.TimeSeconds;
        }
        Keyframes = std::move(NewKeyframes);
        return true;
    }

    bool TransformClip::Sample(double TimeSeconds, bool Loop, Scene::SceneTransform& Result,
        std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        if (Keyframes.empty() || !std::isfinite(TimeSeconds) || TimeSeconds < 0.0)
        {
            ErrorMessage = "Transform clip is empty or sample time is invalid.";
            return false;
        }
        if (Keyframes.size() == 1)
        {
            Result = Keyframes.front().Transform;
            return true;
        }
        const double Start = Keyframes.front().TimeSeconds;
        const double End = Keyframes.back().TimeSeconds;
        const double Duration = End - Start;
        double SampleTime = TimeSeconds;
        if (Loop && Duration > 0.0)
        {
            SampleTime = Start + std::fmod(std::max(0.0, TimeSeconds - Start), Duration);
        }
        else
        {
            SampleTime = std::clamp(SampleTime, Start, End);
        }
        const auto Upper = std::upper_bound(Keyframes.begin(), Keyframes.end(), SampleTime,
            [](double Time, const TransformKeyframe& Keyframe) { return Time < Keyframe.TimeSeconds; });
        if (Upper == Keyframes.begin())
        {
            Result = Upper->Transform;
            return true;
        }
        if (Upper == Keyframes.end())
        {
            Result = Keyframes.back().Transform;
            return true;
        }
        const auto& Right = *Upper;
        const auto& Left = *(Upper - 1);
        const float T = static_cast<float>((SampleTime - Left.TimeSeconds) /
            (Right.TimeSeconds - Left.TimeSeconds));
        Result.Position = Math::Add(Left.Transform.Position,
            Math::Multiply(Math::Subtract(Right.Transform.Position, Left.Transform.Position), T));
        Result.Scale = Math::Add(Left.Transform.Scale,
            Math::Multiply(Math::Subtract(Right.Transform.Scale, Left.Transform.Scale), T));
        Result.Rotation = Slerp(Left.Transform.Rotation, Right.Transform.Rotation, T);
        return true;
    }

    double TransformClip::GetDuration() const noexcept
    {
        return Keyframes.size() < 2 ? 0.0 : Keyframes.back().TimeSeconds - Keyframes.front().TimeSeconds;
    }

    const std::vector<TransformKeyframe>& TransformClip::GetKeyframes() const noexcept
    {
        return Keyframes;
    }
}
