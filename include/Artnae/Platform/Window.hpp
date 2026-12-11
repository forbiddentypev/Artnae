#pragma once

#include <memory>
#include <cstdint>
#include <string>

#include <Artnae/Platform/EventQueue.hpp>
#include <Artnae/Platform/InputState.hpp>
#include <Artnae/Platform/WindowDescription.hpp>

namespace Artnae::Renderer
{
    class OpenGLRenderer;
}

namespace Artnae::Platform
{
    class Window
    {
    public:
        Window() noexcept;
        ~Window();

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        Window(Window&& Other) noexcept;
        Window& operator=(Window&& Other) noexcept;

        [[nodiscard]] bool Create(const WindowDescription& Description, std::string& ErrorMessage);
        void Close() noexcept;
        [[nodiscard]] bool IsOpen() const noexcept;
        [[nodiscard]] std::uint32_t GetId() const noexcept;
        [[nodiscard]] bool PollEvents(EventQueue& Events);
        [[nodiscard]] const InputState& GetInputState() const noexcept;
        [[nodiscard]] WindowSize GetSize() const noexcept;
        [[nodiscard]] bool SetSize(int Width, int Height, std::string& ErrorMessage);
        [[nodiscard]] bool SetTitle(const std::string& Title, std::string& ErrorMessage);

    private:
        friend class Renderer::OpenGLRenderer;
        struct Implementation;
        [[nodiscard]] void* GetNativeHandle() const noexcept;
        [[nodiscard]] bool HasGraphicsSurface() const noexcept;
        std::unique_ptr<Implementation> Impl;
        Renderer::OpenGLRenderer* AttachedRenderer = nullptr;
    };
}
