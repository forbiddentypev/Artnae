#include <Artnae/Renderer/Camera.hpp>

#include <cmath>
#include <exception>

namespace Artnae::Renderer
{
    bool PerspectiveCamera::GetViewProjection(Math::Matrix4& Result, std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        if (!std::isfinite(VerticalFieldOfViewRadians) || VerticalFieldOfViewRadians <= 0.0F ||
            VerticalFieldOfViewRadians >= 3.14159265F || !std::isfinite(AspectRatio) || AspectRatio <= 0.0F ||
            !std::isfinite(NearPlane) || !std::isfinite(FarPlane) || NearPlane <= 0.0F || FarPlane <= NearPlane ||
            Math::Length(Math::Subtract(Target, Position)) <= 1.0e-6F ||
            Math::Length(Math::Cross(Math::Subtract(Target, Position), Up)) <= 1.0e-6F)
        {
            ErrorMessage = "Perspective camera parameters are invalid or degenerate.";
            return false;
        }
        try
        {
            Result = Math::Multiply(Math::CreatePerspective(VerticalFieldOfViewRadians,
                AspectRatio, NearPlane, FarPlane), Math::CreateLookAt(Position, Target, Up));
        }
        catch (const std::exception& Exception)
        {
            ErrorMessage = Exception.what();
            return false;
        }
        return true;
    }
}
