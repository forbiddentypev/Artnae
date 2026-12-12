#pragma once

#include <Artnae/Math/Matrix4.hpp>
#include <Artnae/Math/Quaternion.hpp>
#include <Artnae/Math/Vector3.hpp>

namespace Artnae::Math
{
    [[nodiscard]] Vector3 Add(Vector3 Left, Vector3 Right) noexcept;
    [[nodiscard]] Vector3 Subtract(Vector3 Left, Vector3 Right) noexcept;
    [[nodiscard]] Vector3 Multiply(Vector3 Value, float Scalar) noexcept;
    [[nodiscard]] float Dot(Vector3 Left, Vector3 Right) noexcept;
    [[nodiscard]] Vector3 Cross(Vector3 Left, Vector3 Right) noexcept;
    [[nodiscard]] float Length(Vector3 Value) noexcept;
    [[nodiscard]] Vector3 Normalize(Vector3 Value) noexcept;

    [[nodiscard]] Quaternion CreateQuaternion(Vector3 Axis, float AngleRadians);
    [[nodiscard]] Quaternion Normalize(Quaternion Value);

    [[nodiscard]] Matrix4 Multiply(const Matrix4& Left, const Matrix4& Right) noexcept;
    [[nodiscard]] Matrix4 CreateTranslation(Vector3 Translation) noexcept;
    [[nodiscard]] Matrix4 CreateScale(Vector3 Scale) noexcept;
    [[nodiscard]] Matrix4 CreateRotation(Quaternion Rotation);
    [[nodiscard]] Matrix4 CreateTransform(Vector3 Translation, Quaternion Rotation, Vector3 Scale);
    [[nodiscard]] Matrix4 CreatePerspective(float VerticalFovRadians, float AspectRatio,
        float NearPlane, float FarPlane);
    [[nodiscard]] Matrix4 CreateOrthographic(float Width, float Height);
    [[nodiscard]] Matrix4 CreateLookAt(Vector3 Eye, Vector3 Target, Vector3 Up);
    [[nodiscard]] Vector3 TransformPoint(const Matrix4& Transform, Vector3 Point);
}
