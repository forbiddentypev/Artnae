#pragma once

#include <Artnae/Renderer/OpenGLRenderer.hpp>
#include <Artnae/UI/Layout.hpp>

#include <string>
#include <vector>

namespace Artnae::UI
{
    class Renderer
    {
    public:
        [[nodiscard]] bool BeginFrame(Artnae::Renderer::OpenGLRenderer& Renderer,
            float Width, float Height, std::string& ErrorMessage);
        [[nodiscard]] bool DrawRect(Rect Bounds, Artnae::Renderer::Color Tint,
            std::string& ErrorMessage);
        [[nodiscard]] bool Flush(std::string& ErrorMessage);
        void Cancel() noexcept;

    private:
        Artnae::Renderer::OpenGLRenderer* ActiveRenderer = nullptr;
        Math::Matrix4 PreviousViewProjection;
        std::vector<Artnae::Renderer::Vertex> Vertices;
    };
}
