#pragma once

#include <memory>
#include <span>
#include <string>

#include <Artnae/Math/Matrix4.hpp>
#include <Artnae/Platform/Window.hpp>
#include <Artnae/Renderer/Color.hpp>
#include <Artnae/Renderer/Vertex.hpp>

namespace Artnae::Renderer
{
    enum class OpenGLProfile
    {
        Core,
        Embedded
    };

    struct OpenGLRendererDescription
    {
        int MajorVersion = 3;
        int MinorVersion = 3;
        int DepthBits = 24;
        OpenGLProfile Profile = OpenGLProfile::Core;
    };

    class OpenGLRenderer
    {
    public:
        // Initialize and use on the window thread. Closing the window shuts its attached renderer down.
        OpenGLRenderer() noexcept;
        ~OpenGLRenderer();

        OpenGLRenderer(const OpenGLRenderer&) = delete;
        OpenGLRenderer& operator=(const OpenGLRenderer&) = delete;
        OpenGLRenderer(OpenGLRenderer&& Other) noexcept;
        OpenGLRenderer& operator=(OpenGLRenderer&& Other) noexcept;

        [[nodiscard]] bool Initialize(Platform::Window& Window, std::string& ErrorMessage,
            const OpenGLRendererDescription& Description = {});
        void Shutdown() noexcept;
        [[nodiscard]] bool IsInitialized() const noexcept;
        [[nodiscard]] std::string GetVersionString() const;
        [[nodiscard]] bool SetSwapInterval(int Interval, std::string& ErrorMessage);
        void SetViewProjection(const Math::Matrix4& ViewProjection) noexcept;
        [[nodiscard]] bool Clear(Color ClearColor, std::string& ErrorMessage);
        [[nodiscard]] bool DrawTriangles(std::span<const Vertex> Vertices,
            const Math::Matrix4& ModelTransform, std::string& ErrorMessage);
        [[nodiscard]] bool Present(std::string& ErrorMessage);

    private:
        struct Implementation;
        std::unique_ptr<Implementation> Impl;
        Math::Matrix4 ViewProjection;
    };
}
