#pragma once

#include <memory>
#include <cstdint>
#include <cstddef>
#include <span>
#include <string>

#include <Artnae/Math/Matrix4.hpp>
#include <Artnae/Platform/Window.hpp>
#include <Artnae/Renderer/Color.hpp>
#include <Artnae/Renderer/Vertex.hpp>
#include <Artnae/Resources/ResourceManager.hpp>

namespace Artnae::Renderer
{
    using MeshId = std::uint64_t;
    using TextureId = std::uint64_t;

    struct MeshDescription
    {
        std::span<const Vertex> Vertices;
        std::span<const std::uint32_t> Indices;
    };

    struct TextureDescription
    {
        int Width = 0;
        int Height = 0;
        std::span<const std::byte> Rgba8Pixels;
    };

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
        [[nodiscard]] const Math::Matrix4& GetViewProjection() const noexcept;
        [[nodiscard]] bool Clear(Color ClearColor, std::string& ErrorMessage);
        [[nodiscard]] bool DrawTriangles(std::span<const Vertex> Vertices,
            const Math::Matrix4& ModelTransform, std::string& ErrorMessage);
        [[nodiscard]] bool CreateMesh(const MeshDescription& Description, MeshId& Id,
            std::string& ErrorMessage);
        [[nodiscard]] bool CreateMesh(const Resources::ModelResource& Model, MeshId& Id,
            std::string& ErrorMessage);
        [[nodiscard]] bool DestroyMesh(MeshId Id) noexcept;
        [[nodiscard]] bool DrawMesh(MeshId Id, const Math::Matrix4& ModelTransform,
            std::string& ErrorMessage, Color MaterialTint = {});
        [[nodiscard]] bool CreateTexture(const TextureDescription& Description, TextureId& Id,
            std::string& ErrorMessage);
        [[nodiscard]] bool CreateTexture(const Resources::ImageResource& Image, TextureId& Id,
            std::string& ErrorMessage);
        [[nodiscard]] bool DestroyTexture(TextureId Id) noexcept;
        [[nodiscard]] bool DrawMesh(MeshId Id, const Math::Matrix4& ModelTransform,
            TextureId Texture, std::string& ErrorMessage, Color MaterialTint = {});
        [[nodiscard]] bool Present(std::string& ErrorMessage);
        [[nodiscard]] bool BeginOverlay(std::string& ErrorMessage);
        void EndOverlay() noexcept;

    private:
        struct Implementation;
        std::unique_ptr<Implementation> Impl;
        Math::Matrix4 ViewProjection;
    };
}
