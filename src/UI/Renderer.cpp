#include <Artnae/UI/Renderer.hpp>
#include <Artnae/Math/Functions.hpp>

#include <cmath>
#include <exception>

namespace Artnae::UI
{
    bool Renderer::BeginFrame(Artnae::Renderer::OpenGLRenderer& Renderer,
        float Width, float Height, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (ActiveRenderer != nullptr)
        {
            ErrorMessage = "UI frame is already active.";
            return false;
        }
        if (!Renderer.IsInitialized())
        {
            ErrorMessage = "UI rendering requires an initialized OpenGL renderer.";
            return false;
        }
        try
        {
            PreviousViewProjection = Renderer.GetViewProjection();
            Renderer.SetViewProjection(Math::CreateOrthographic(Width, Height));
        }
        catch (const std::exception& Exception)
        {
            ErrorMessage = Exception.what();
            return false;
        }
        if (!Renderer.BeginOverlay(ErrorMessage))
        {
            Renderer.SetViewProjection(PreviousViewProjection);
            return false;
        }
        ActiveRenderer = &Renderer;
        Vertices.clear();
        return true;
    }

    bool Renderer::DrawRect(Rect Bounds, Artnae::Renderer::Color Tint, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (ActiveRenderer == nullptr)
        {
            ErrorMessage = "BeginFrame must be called before drawing UI.";
            return false;
        }
        if (!std::isfinite(Bounds.X) || !std::isfinite(Bounds.Y) || !std::isfinite(Bounds.Width) ||
            !std::isfinite(Bounds.Height) || Bounds.Width <= 0.0F || Bounds.Height <= 0.0F ||
            !std::isfinite(Bounds.X + Bounds.Width) || !std::isfinite(Bounds.Y + Bounds.Height) ||
            !std::isfinite(Tint.Red) || !std::isfinite(Tint.Green) ||
            !std::isfinite(Tint.Blue) || !std::isfinite(Tint.Alpha))
        {
            ErrorMessage = "UI rectangle bounds and color must be finite with positive dimensions.";
            return false;
        }
        const float Left = Bounds.X;
        const float Top = Bounds.Y;
        const float Right = Left + Bounds.Width;
        const float Bottom = Top + Bounds.Height;
        const auto Add = [this, Tint](float X, float Y)
        {
            Vertices.push_back({{X, Y, 0.0F}, Tint});
        };
        Add(Left, Top); Add(Right, Top); Add(Right, Bottom);
        Add(Left, Top); Add(Right, Bottom); Add(Left, Bottom);
        return true;
    }

    bool Renderer::Flush(std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (ActiveRenderer == nullptr)
        {
            ErrorMessage = "No UI frame is active.";
            return false;
        }
        Artnae::Renderer::OpenGLRenderer* Renderer = ActiveRenderer;
        const bool Drawn = Renderer->DrawTriangles(Vertices, Math::Matrix4{}, ErrorMessage);
        Renderer->EndOverlay();
        Renderer->SetViewProjection(PreviousViewProjection);
        ActiveRenderer = nullptr;
        Vertices.clear();
        return Drawn;
    }

    void Renderer::Cancel() noexcept
    {
        if (ActiveRenderer != nullptr)
        {
            ActiveRenderer->EndOverlay();
            ActiveRenderer->SetViewProjection(PreviousViewProjection);
            ActiveRenderer = nullptr;
        }
        Vertices.clear();
    }
}
