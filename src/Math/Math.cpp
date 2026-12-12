#include <Artnae/Math/Functions.hpp>

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <cmath>
#include <limits>
#include <stdexcept>

namespace Artnae::Math
{
    namespace
    {
        glm::vec3 ToGlm(Vector3 Value) noexcept
        {
            return {Value.X, Value.Y, Value.Z};
        }

        Vector3 FromGlm(glm::vec3 Value) noexcept
        {
            return {Value.x, Value.y, Value.z};
        }

        glm::quat ToGlm(Quaternion Value) noexcept
        {
            return {Value.W, Value.X, Value.Y, Value.Z};
        }

        glm::mat4 ToGlm(const Matrix4& Value) noexcept
        {
            glm::mat4 Result(0.0F);
            for (std::size_t Column = 0; Column < 4; ++Column)
            {
                for (std::size_t Row = 0; Row < 4; ++Row)
                {
                    Result[static_cast<glm::length_t>(Column)][static_cast<glm::length_t>(Row)] =
                        Value.Elements[Column * 4 + Row];
                }
            }
            return Result;
        }

        Matrix4 FromGlm(const glm::mat4& Value) noexcept
        {
            Matrix4 Result;
            for (std::size_t Column = 0; Column < 4; ++Column)
            {
                for (std::size_t Row = 0; Row < 4; ++Row)
                {
                    Result.Elements[Column * 4 + Row] =
                        Value[static_cast<glm::length_t>(Column)][static_cast<glm::length_t>(Row)];
                }
            }
            return Result;
        }

        bool IsFinite(Vector3 Value) noexcept
        {
            return std::isfinite(Value.X) && std::isfinite(Value.Y) && std::isfinite(Value.Z);
        }
    }

    float Matrix4::At(std::size_t Row, std::size_t Column) const
    {
        if (Row >= 4 || Column >= 4)
        {
            throw std::out_of_range("Matrix4 index is outside the 4x4 matrix.");
        }
        return Elements[Column * 4 + Row];
    }

    float& Matrix4::At(std::size_t Row, std::size_t Column)
    {
        if (Row >= 4 || Column >= 4)
        {
            throw std::out_of_range("Matrix4 index is outside the 4x4 matrix.");
        }
        return Elements[Column * 4 + Row];
    }

    Vector3 Add(Vector3 Left, Vector3 Right) noexcept
    {
        return FromGlm(ToGlm(Left) + ToGlm(Right));
    }

    Vector3 Subtract(Vector3 Left, Vector3 Right) noexcept
    {
        return FromGlm(ToGlm(Left) - ToGlm(Right));
    }

    Vector3 Multiply(Vector3 Value, float Scalar) noexcept
    {
        return FromGlm(ToGlm(Value) * Scalar);
    }

    float Dot(Vector3 Left, Vector3 Right) noexcept
    {
        return glm::dot(ToGlm(Left), ToGlm(Right));
    }

    Vector3 Cross(Vector3 Left, Vector3 Right) noexcept
    {
        return FromGlm(glm::cross(ToGlm(Left), ToGlm(Right)));
    }

    float Length(Vector3 Value) noexcept
    {
        return glm::length(ToGlm(Value));
    }

    Vector3 Normalize(Vector3 Value) noexcept
    {
        const float Magnitude = Length(Value);
        if (!std::isfinite(Magnitude) || Magnitude <= std::numeric_limits<float>::epsilon())
        {
            return {};
        }
        return Multiply(Value, 1.0F / Magnitude);
    }

    Quaternion CreateQuaternion(Vector3 Axis, float AngleRadians)
    {
        const float AxisLength = Length(Axis);
        if (!IsFinite(Axis) || !std::isfinite(AngleRadians) ||
            !std::isfinite(AxisLength) || AxisLength <= std::numeric_limits<float>::epsilon())
        {
            throw std::invalid_argument("Quaternion axis and angle must be finite, with a nonzero axis.");
        }
        const glm::quat Result = glm::angleAxis(AngleRadians, glm::normalize(ToGlm(Axis)));
        return {Result.x, Result.y, Result.z, Result.w};
    }

    Quaternion Normalize(Quaternion Value)
    {
        const glm::quat Input = ToGlm(Value);
        const float Magnitude = glm::length(Input);
        if (!std::isfinite(Magnitude) || Magnitude <= std::numeric_limits<float>::epsilon())
        {
            throw std::invalid_argument("Cannot normalize a zero or non-finite quaternion.");
        }
        const glm::quat Result = glm::normalize(Input);
        return {Result.x, Result.y, Result.z, Result.w};
    }

    Matrix4 Multiply(const Matrix4& Left, const Matrix4& Right) noexcept
    {
        return FromGlm(ToGlm(Left) * ToGlm(Right));
    }

    Matrix4 CreateTranslation(Vector3 Translation) noexcept
    {
        return FromGlm(glm::translate(glm::mat4(1.0F), ToGlm(Translation)));
    }

    Matrix4 CreateScale(Vector3 Scale) noexcept
    {
        return FromGlm(glm::scale(glm::mat4(1.0F), ToGlm(Scale)));
    }

    Matrix4 CreateRotation(Quaternion Rotation)
    {
        return FromGlm(glm::mat4_cast(ToGlm(Normalize(Rotation))));
    }

    Matrix4 CreateTransform(Vector3 Translation, Quaternion Rotation, Vector3 Scale)
    {
        return Multiply(Multiply(CreateTranslation(Translation), CreateRotation(Rotation)), CreateScale(Scale));
    }

    Matrix4 CreatePerspective(float VerticalFovRadians, float AspectRatio, float NearPlane, float FarPlane)
    {
        constexpr float Pi = 3.14159265358979323846F;
        if (!std::isfinite(VerticalFovRadians) || VerticalFovRadians <= 0.0F || VerticalFovRadians >= Pi ||
            !std::isfinite(AspectRatio) || AspectRatio <= 0.0F ||
            !std::isfinite(NearPlane) || NearPlane <= 0.0F ||
            !std::isfinite(FarPlane) || FarPlane <= NearPlane)
        {
            throw std::invalid_argument("Perspective parameters are outside their valid ranges.");
        }
        return FromGlm(glm::perspectiveRH_NO(VerticalFovRadians, AspectRatio, NearPlane, FarPlane));
    }

    Matrix4 CreateOrthographic(float Width, float Height)
    {
        if (!std::isfinite(Width) || !std::isfinite(Height) || Width <= 0.0F || Height <= 0.0F)
        {
            throw std::invalid_argument("Orthographic viewport dimensions must be finite and positive.");
        }
        Matrix4 Result;
        Result.At(0, 0) = 2.0F / Width;
        Result.At(1, 1) = -2.0F / Height;
        Result.At(0, 3) = -1.0F;
        Result.At(1, 3) = 1.0F;
        return Result;
    }

    Matrix4 CreateLookAt(Vector3 Eye, Vector3 Target, Vector3 Up)
    {
        const Vector3 Direction = Subtract(Target, Eye);
        const float DirectionLength = Length(Direction);
        const float UpLength = Length(Up);
        if (!IsFinite(Eye) || !IsFinite(Target) || !IsFinite(Up) || !std::isfinite(DirectionLength) ||
            !std::isfinite(UpLength) || DirectionLength <= std::numeric_limits<float>::epsilon() ||
            UpLength <= std::numeric_limits<float>::epsilon() ||
            Length(Cross(Normalize(Direction), Normalize(Up))) <= std::numeric_limits<float>::epsilon())
        {
            throw std::invalid_argument("Look-at vectors must be finite and define a non-degenerate view.");
        }
        return FromGlm(glm::lookAtRH(ToGlm(Eye), ToGlm(Target), ToGlm(Normalize(Up))));
    }

    Vector3 TransformPoint(const Matrix4& Transform, Vector3 Point)
    {
        const glm::vec4 Result = ToGlm(Transform) * glm::vec4(ToGlm(Point), 1.0F);
        if (!std::isfinite(Result.w) || std::abs(Result.w) <= std::numeric_limits<float>::epsilon())
        {
            throw std::domain_error("Point transform produced an invalid homogeneous coordinate.");
        }
        const glm::vec3 TransformedPoint = glm::vec3(Result) / Result.w;
        if (!std::isfinite(TransformedPoint.x) || !std::isfinite(TransformedPoint.y) ||
            !std::isfinite(TransformedPoint.z))
        {
            throw std::domain_error("Point transform produced non-finite coordinates.");
        }
        return FromGlm(TransformedPoint);
    }
}
