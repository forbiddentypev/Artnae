#include <Artnae/Platform/Window.hpp>
#include <Artnae/Renderer/OpenGLRenderer.hpp>

#include <array>
#include <string>
#include <utility>

int main()
{
    Artnae::Platform::Window Window;
    Artnae::Platform::WindowDescription WindowSettings;
    WindowSettings.Title = "Artnae offscreen renderer test";
    WindowSettings.Width = 64;
    WindowSettings.Height = 64;
    WindowSettings.HighPixelDensity = false;
    WindowSettings.GraphicsSurface = true;
    std::string ErrorMessage;
    if (!Window.Create(WindowSettings, ErrorMessage))
    {
        return 1;
    }

    Artnae::Renderer::OpenGLRenderer Renderer;
    Artnae::Renderer::OpenGLRendererDescription RendererSettings;
    RendererSettings.Profile = Artnae::Renderer::OpenGLProfile::Embedded;
    RendererSettings.MajorVersion = 3;
    RendererSettings.MinorVersion = 0;
    if (!Renderer.Initialize(Window, ErrorMessage, RendererSettings) || !Renderer.IsInitialized() ||
        Renderer.GetVersionString().empty())
    {
        return 2;
    }
    Artnae::Renderer::OpenGLRenderer MovedRenderer(std::move(Renderer));
    if (!MovedRenderer.IsInitialized() || Renderer.IsInitialized())
    {
        return 4;
    }

    const std::array<Artnae::Renderer::Vertex, 3> Triangle{{
        {{-0.8F, -0.8F, 0.0F}, {1.0F, 0.0F, 0.0F, 1.0F}},
        {{0.8F, -0.8F, 0.0F}, {0.0F, 1.0F, 0.0F, 1.0F}},
        {{0.0F, 0.8F, 0.0F}, {0.0F, 0.0F, 1.0F, 1.0F}}}};
    MovedRenderer.SetViewProjection(Artnae::Math::Matrix4{});
    if (!MovedRenderer.Clear({0.1F, 0.2F, 0.3F, 1.0F}, ErrorMessage) ||
        !MovedRenderer.DrawTriangles(Triangle, Artnae::Math::Matrix4{}, ErrorMessage) ||
        !MovedRenderer.Present(ErrorMessage))
    {
        return 3;
    }
    const std::array<Artnae::Renderer::Vertex, 2> IncompleteTriangle{};
    if (MovedRenderer.DrawTriangles(IncompleteTriangle, Artnae::Math::Matrix4{}, ErrorMessage) ||
        ErrorMessage.empty())
    {
        return 5;
    }
    Window.Close();
    if (MovedRenderer.IsInitialized())
    {
        return 6;
    }
    return 0;
}
