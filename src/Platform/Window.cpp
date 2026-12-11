#include <Artnae/Platform/Window.hpp>
#include <Artnae/Renderer/OpenGLRenderer.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Artnae::Platform
{
    namespace
    {
        struct SdlRuntimeLease
        {
            ~SdlRuntimeLease() { SDL_Quit(); }
        };

        std::mutex SdlRuntimeMutex;
        std::weak_ptr<SdlRuntimeLease> SdlRuntime;

        std::shared_ptr<SdlRuntimeLease> AcquireSdlRuntime(std::string& ErrorMessage)
        {
            std::lock_guard Lock(SdlRuntimeMutex);
            if (auto ExistingLease = SdlRuntime.lock())
            {
                return ExistingLease;
            }

            auto NewLease = std::make_shared<SdlRuntimeLease>();
            if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
            {
                ErrorMessage = SDL_GetError();
                return {};
            }
            SdlRuntime = NewLease;
            return NewLease;
        }

        KeyCode TranslateKey(SDL_Scancode Scancode) noexcept
        {
            static constexpr std::array<KeyCode, 26> Letters{
                KeyCode::A, KeyCode::B, KeyCode::C, KeyCode::D, KeyCode::E, KeyCode::F, KeyCode::G,
                KeyCode::H, KeyCode::I, KeyCode::J, KeyCode::K, KeyCode::L, KeyCode::M, KeyCode::N,
                KeyCode::O, KeyCode::P, KeyCode::Q, KeyCode::R, KeyCode::S, KeyCode::T, KeyCode::U,
                KeyCode::V, KeyCode::W, KeyCode::X, KeyCode::Y, KeyCode::Z};
            static constexpr std::array<KeyCode, 10> Digits{
                KeyCode::Digit1, KeyCode::Digit2, KeyCode::Digit3, KeyCode::Digit4, KeyCode::Digit5,
                KeyCode::Digit6, KeyCode::Digit7, KeyCode::Digit8, KeyCode::Digit9, KeyCode::Digit0};

            if (Scancode >= SDL_SCANCODE_A && Scancode <= SDL_SCANCODE_Z)
            {
                return Letters[static_cast<std::size_t>(Scancode - SDL_SCANCODE_A)];
            }
            if (Scancode >= SDL_SCANCODE_1 && Scancode <= SDL_SCANCODE_9)
            {
                return Digits[static_cast<std::size_t>(Scancode - SDL_SCANCODE_1)];
            }
            if (Scancode == SDL_SCANCODE_0)
            {
                return KeyCode::Digit0;
            }
            if (Scancode >= SDL_SCANCODE_F1 && Scancode <= SDL_SCANCODE_F12)
            {
                return static_cast<KeyCode>(static_cast<std::uint8_t>(KeyCode::F1) +
                    static_cast<std::uint8_t>(Scancode - SDL_SCANCODE_F1));
            }

            switch (Scancode)
            {
            case SDL_SCANCODE_ESCAPE: return KeyCode::Escape;
            case SDL_SCANCODE_RETURN: return KeyCode::Enter;
            case SDL_SCANCODE_TAB: return KeyCode::Tab;
            case SDL_SCANCODE_BACKSPACE: return KeyCode::Backspace;
            case SDL_SCANCODE_SPACE: return KeyCode::Space;
            case SDL_SCANCODE_INSERT: return KeyCode::Insert;
            case SDL_SCANCODE_DELETE: return KeyCode::Delete;
            case SDL_SCANCODE_HOME: return KeyCode::Home;
            case SDL_SCANCODE_END: return KeyCode::End;
            case SDL_SCANCODE_PAGEUP: return KeyCode::PageUp;
            case SDL_SCANCODE_PAGEDOWN: return KeyCode::PageDown;
            case SDL_SCANCODE_LEFT: return KeyCode::Left;
            case SDL_SCANCODE_RIGHT: return KeyCode::Right;
            case SDL_SCANCODE_UP: return KeyCode::Up;
            case SDL_SCANCODE_DOWN: return KeyCode::Down;
            case SDL_SCANCODE_LSHIFT: return KeyCode::LeftShift;
            case SDL_SCANCODE_RSHIFT: return KeyCode::RightShift;
            case SDL_SCANCODE_LCTRL: return KeyCode::LeftControl;
            case SDL_SCANCODE_RCTRL: return KeyCode::RightControl;
            case SDL_SCANCODE_LALT: return KeyCode::LeftAlt;
            case SDL_SCANCODE_RALT: return KeyCode::RightAlt;
            default: return KeyCode::Unknown;
            }
        }

        MouseButton TranslateMouseButton(std::uint8_t Button) noexcept
        {
            switch (Button)
            {
            case SDL_BUTTON_LEFT: return MouseButton::Left;
            case SDL_BUTTON_MIDDLE: return MouseButton::Middle;
            case SDL_BUTTON_RIGHT: return MouseButton::Right;
            case SDL_BUTTON_X1: return MouseButton::X1;
            case SDL_BUTTON_X2: return MouseButton::X2;
            default: return MouseButton::Unknown;
            }
        }

        GamepadAxis TranslateGamepadAxis(std::uint8_t Axis) noexcept
        {
            switch (Axis)
            {
            case SDL_GAMEPAD_AXIS_LEFTX: return GamepadAxis::LeftX;
            case SDL_GAMEPAD_AXIS_LEFTY: return GamepadAxis::LeftY;
            case SDL_GAMEPAD_AXIS_RIGHTX: return GamepadAxis::RightX;
            case SDL_GAMEPAD_AXIS_RIGHTY: return GamepadAxis::RightY;
            case SDL_GAMEPAD_AXIS_LEFT_TRIGGER: return GamepadAxis::LeftTrigger;
            case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER: return GamepadAxis::RightTrigger;
            default: return GamepadAxis::Count;
            }
        }

        GamepadButton TranslateGamepadButton(std::uint8_t Button) noexcept
        {
            switch (Button)
            {
            case SDL_GAMEPAD_BUTTON_SOUTH: return GamepadButton::South;
            case SDL_GAMEPAD_BUTTON_EAST: return GamepadButton::East;
            case SDL_GAMEPAD_BUTTON_WEST: return GamepadButton::West;
            case SDL_GAMEPAD_BUTTON_NORTH: return GamepadButton::North;
            case SDL_GAMEPAD_BUTTON_BACK: return GamepadButton::Back;
            case SDL_GAMEPAD_BUTTON_GUIDE: return GamepadButton::Guide;
            case SDL_GAMEPAD_BUTTON_START: return GamepadButton::Start;
            case SDL_GAMEPAD_BUTTON_LEFT_STICK: return GamepadButton::LeftStick;
            case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return GamepadButton::RightStick;
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return GamepadButton::LeftShoulder;
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return GamepadButton::RightShoulder;
            case SDL_GAMEPAD_BUTTON_DPAD_UP: return GamepadButton::DPadUp;
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return GamepadButton::DPadDown;
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return GamepadButton::DPadLeft;
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return GamepadButton::DPadRight;
            default: return GamepadButton::Count;
            }
        }

        float NormalizeGamepadAxis(GamepadAxis Axis, Sint16 Value) noexcept
        {
            if (Axis == GamepadAxis::LeftTrigger || Axis == GamepadAxis::RightTrigger)
            {
                return static_cast<float>(std::max<Sint16>(0, Value)) / 32767.0F;
            }
            return Value < 0
                ? static_cast<float>(Value) / 32768.0F
                : static_cast<float>(Value) / 32767.0F;
        }
    }

    struct Window::Implementation
    {
        static std::mutex RegistryMutex;
        static std::unordered_map<SDL_WindowID, Implementation*> RegisteredWindows;

        Implementation()
        {
            PendingEvents.reserve(32);
            IncomingEvents.reserve(64);
            FrameEvents.reserve(32);
        }

        ~Implementation()
        {
            if (Registered)
            {
                std::lock_guard Lock(RegistryMutex);
                RegisteredWindows.erase(Id);
            }
            if (NativeWindow != nullptr)
            {
                for (auto& [Id, Gamepad] : Gamepads)
                {
                    (void)Id;
                    SDL_CloseGamepad(Gamepad);
                }
                Gamepads.clear();
                SDL_DestroyWindow(NativeWindow);
            }
        }

        SDL_Window* NativeWindow = nullptr;
        SDL_WindowID Id = 0;
        bool Open = false;
        bool Registered = false;
        bool GraphicsSurface = false;
        InputState Input;
        std::shared_ptr<SdlRuntimeLease> Runtime;
        std::unordered_map<SDL_JoystickID, SDL_Gamepad*> Gamepads;
        std::vector<SDL_Event> PendingEvents;
        std::vector<SDL_Event> IncomingEvents;
        std::vector<SDL_Event> FrameEvents;
    };

    std::mutex Window::Implementation::RegistryMutex;
    std::unordered_map<SDL_WindowID, Window::Implementation*> Window::Implementation::RegisteredWindows;

    Window::Window() noexcept = default;
    Window::~Window() { Close(); }
    Window::Window(Window&& Other) noexcept
    {
        if (Other.AttachedRenderer != nullptr)
        {
            Other.AttachedRenderer->Shutdown();
        }
        Impl = std::move(Other.Impl);
    }

    Window& Window::operator=(Window&& Other) noexcept
    {
        if (this != &Other)
        {
            Close();
            if (Other.AttachedRenderer != nullptr)
            {
                Other.AttachedRenderer->Shutdown();
            }
            Impl = std::move(Other.Impl);
        }
        return *this;
    }

    bool Window::Create(const WindowDescription& Description, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (IsOpen())
        {
            ErrorMessage = "Window is already open.";
            return false;
        }
        if (Description.Title.empty() || Description.Width <= 0 || Description.Height <= 0)
        {
            ErrorMessage = "Window title must not be empty and dimensions must be positive.";
            return false;
        }

        auto NewImplementation = std::make_unique<Implementation>();
        NewImplementation->Runtime = AcquireSdlRuntime(ErrorMessage);
        if (!NewImplementation->Runtime)
        {
            return false;
        }

        SDL_WindowFlags Flags = 0;
        if (Description.Resizable)
        {
            Flags |= SDL_WINDOW_RESIZABLE;
        }
        if (Description.HighPixelDensity)
        {
            Flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
        }
        if (Description.GraphicsSurface)
        {
            Flags |= SDL_WINDOW_OPENGL;
        }

        NewImplementation->NativeWindow = SDL_CreateWindow(
            Description.Title.c_str(), Description.Width, Description.Height, Flags);
        if (NewImplementation->NativeWindow == nullptr)
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        NewImplementation->Id = SDL_GetWindowID(NewImplementation->NativeWindow);
        if (NewImplementation->Id == 0)
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        NewImplementation->Open = true;
        NewImplementation->GraphicsSurface = Description.GraphicsSurface;
        Impl = std::move(NewImplementation);
        bool Inserted = false;
        {
            std::lock_guard Lock(Implementation::RegistryMutex);
            Inserted = Implementation::RegisteredWindows.emplace(Impl->Id, Impl.get()).second;
        }
        if (!Inserted)
        {
            ErrorMessage = "SDL returned a window identifier that is already in use.";
            Impl.reset();
            return false;
        }
        Impl->Registered = true;

        const auto LoadGamepadState = [this](SDL_Gamepad* Gamepad)
        {
            const auto Id = SDL_GetGamepadID(Gamepad);
            Impl->Input.ConnectGamepad(Id);
            for (int AxisIndex = 0; AxisIndex < SDL_GAMEPAD_AXIS_COUNT; ++AxisIndex)
            {
                const auto Axis = TranslateGamepadAxis(static_cast<std::uint8_t>(AxisIndex));
                Impl->Input.SetGamepadAxis(Id, Axis,
                    NormalizeGamepadAxis(Axis, SDL_GetGamepadAxis(Gamepad,
                        static_cast<SDL_GamepadAxis>(AxisIndex))));
            }
            for (int ButtonIndex = 0; ButtonIndex < SDL_GAMEPAD_BUTTON_COUNT; ++ButtonIndex)
            {
                const auto Button = TranslateGamepadButton(static_cast<std::uint8_t>(ButtonIndex));
                if (Button != GamepadButton::Count)
                {
                    Impl->Input.SetGamepadButton(Id, Button, SDL_GetGamepadButton(Gamepad,
                        static_cast<SDL_GamepadButton>(ButtonIndex)));
                }
            }
        };

        int GamepadCount = 0;
        SDL_JoystickID* GamepadIds = SDL_GetGamepads(&GamepadCount);
        if (GamepadIds != nullptr)
        {
            for (int Index = 0; Index < GamepadCount; ++Index)
            {
                SDL_Gamepad* Gamepad = SDL_OpenGamepad(GamepadIds[Index]);
                if (Gamepad != nullptr)
                {
                    const auto Id = SDL_GetGamepadID(Gamepad);
                    Impl->Gamepads.emplace(Id, Gamepad);
                    LoadGamepadState(Gamepad);
                }
            }
            SDL_free(GamepadIds);
        }
        return true;
    }

    void Window::Close() noexcept
    {
        if (AttachedRenderer != nullptr)
        {
            AttachedRenderer->Shutdown();
        }
        Impl.reset();
    }

    bool Window::IsOpen() const noexcept
    {
        return Impl && Impl->Open;
    }

    std::uint32_t Window::GetId() const noexcept
    {
        return Impl ? Impl->Id : 0;
    }

    void* Window::GetNativeHandle() const noexcept
    {
        return Impl ? Impl->NativeWindow : nullptr;
    }

    bool Window::HasGraphicsSurface() const noexcept
    {
        return Impl && Impl->GraphicsSurface;
    }

    bool Window::PollEvents(EventQueue& Events)
    {
        Events.Clear();
        if (!IsOpen())
        {
            return false;
        }

        Impl->Input.BeginFrame();
        Impl->IncomingEvents.clear();
        SDL_Event SdlEvent;
        while (SDL_PollEvent(&SdlEvent))
        {
            Impl->IncomingEvents.push_back(SdlEvent);
        }

        {
            std::lock_guard Lock(Implementation::RegistryMutex);
            for (const auto& NewEvent : Impl->IncomingEvents)
            {
                if (NewEvent.type == SDL_EVENT_QUIT)
                {
                    for (auto& [Id, RegisteredWindow] : Implementation::RegisteredWindows)
                    {
                        (void)Id;
                        RegisteredWindow->PendingEvents.push_back(NewEvent);
                    }
                    continue;
                }

                if (NewEvent.type == SDL_EVENT_GAMEPAD_ADDED ||
                    NewEvent.type == SDL_EVENT_GAMEPAD_REMOVED ||
                    NewEvent.type == SDL_EVENT_GAMEPAD_AXIS_MOTION ||
                    NewEvent.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
                    NewEvent.type == SDL_EVENT_GAMEPAD_BUTTON_UP)
                {
                    for (auto& [Id, RegisteredWindow] : Implementation::RegisteredWindows)
                    {
                        (void)Id;
                        RegisteredWindow->PendingEvents.push_back(NewEvent);
                    }
                    continue;
                }

                SDL_WindowID EventWindowId = 0;
                switch (NewEvent.type)
                {
                case SDL_EVENT_WINDOW_RESIZED:
                case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                case SDL_EVENT_WINDOW_FOCUS_LOST:
                    EventWindowId = NewEvent.window.windowID;
                    break;
                case SDL_EVENT_KEY_DOWN:
                case SDL_EVENT_KEY_UP:
                    EventWindowId = NewEvent.key.windowID;
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    EventWindowId = NewEvent.motion.windowID;
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    EventWindowId = NewEvent.button.windowID;
                    break;
                case SDL_EVENT_MOUSE_WHEEL:
                    EventWindowId = NewEvent.wheel.windowID;
                    break;
                default:
                    break;
                }

                const auto RegisteredWindow = Implementation::RegisteredWindows.find(EventWindowId);
                if (RegisteredWindow != Implementation::RegisteredWindows.end())
                {
                    RegisteredWindow->second->PendingEvents.push_back(NewEvent);
                }
            }

            Impl->FrameEvents.clear();
            Impl->FrameEvents.insert(
                Impl->FrameEvents.end(), Impl->PendingEvents.begin(), Impl->PendingEvents.end());
            Impl->PendingEvents.clear();
        }

        const auto LoadGamepadState = [this](SDL_Gamepad* Gamepad)
        {
            const auto Id = SDL_GetGamepadID(Gamepad);
            Impl->Input.ConnectGamepad(Id);
            for (int AxisIndex = 0; AxisIndex < SDL_GAMEPAD_AXIS_COUNT; ++AxisIndex)
            {
                const auto Axis = TranslateGamepadAxis(static_cast<std::uint8_t>(AxisIndex));
                Impl->Input.SetGamepadAxis(Id, Axis,
                    NormalizeGamepadAxis(Axis, SDL_GetGamepadAxis(Gamepad,
                        static_cast<SDL_GamepadAxis>(AxisIndex))));
            }
            for (int ButtonIndex = 0; ButtonIndex < SDL_GAMEPAD_BUTTON_COUNT; ++ButtonIndex)
            {
                const auto Button = TranslateGamepadButton(static_cast<std::uint8_t>(ButtonIndex));
                if (Button != GamepadButton::Count)
                {
                    Impl->Input.SetGamepadButton(Id, Button, SDL_GetGamepadButton(Gamepad,
                        static_cast<SDL_GamepadButton>(ButtonIndex)));
                }
            }
        };

        for (const auto& WindowEvent : Impl->FrameEvents)
        {
            switch (WindowEvent.type)
            {
            case SDL_EVENT_QUIT:
                Impl->Open = false;
                Events.Push({.Type = EventType::QuitRequested});
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                Impl->Open = false;
                Events.Push({.Type = EventType::QuitRequested});
                break;
            case SDL_EVENT_WINDOW_RESIZED:
                Events.Push({.Type = EventType::WindowResized,
                    .Width = WindowEvent.window.data1, .Height = WindowEvent.window.data2});
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                Impl->Input.Clear();
                break;
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
            {
                const auto Key = TranslateKey(WindowEvent.key.scancode);
                const bool IsDown = WindowEvent.type == SDL_EVENT_KEY_DOWN;
                Impl->Input.SetKey(Key, IsDown);
                if (Key != KeyCode::Unknown)
                {
                    Events.Push({.Type = IsDown ? EventType::KeyPressed : EventType::KeyReleased,
                        .Key = Key, .IsRepeat = WindowEvent.key.repeat});
                }
                break;
            }
            case SDL_EVENT_MOUSE_MOTION:
                Impl->Input.MoveMouse(WindowEvent.motion.x, WindowEvent.motion.y,
                    WindowEvent.motion.xrel, WindowEvent.motion.yrel);
                Events.Push({.Type = EventType::MouseMoved,
                    .X = WindowEvent.motion.x, .Y = WindowEvent.motion.y,
                    .DeltaX = WindowEvent.motion.xrel, .DeltaY = WindowEvent.motion.yrel});
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
            {
                const auto Button = TranslateMouseButton(WindowEvent.button.button);
                const bool IsDown = WindowEvent.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
                Impl->Input.SetMouseButton(Button, IsDown);
                if (Button != MouseButton::Unknown)
                {
                    Events.Push({.Type = IsDown ? EventType::MouseButtonPressed : EventType::MouseButtonReleased,
                        .Button = Button, .X = WindowEvent.button.x, .Y = WindowEvent.button.y});
                }
                break;
            }
            case SDL_EVENT_MOUSE_WHEEL:
                Events.Push({.Type = EventType::MouseWheel,
                    .X = WindowEvent.wheel.x, .Y = WindowEvent.wheel.y});
                break;
            case SDL_EVENT_GAMEPAD_ADDED:
            {
                const auto DeviceId = WindowEvent.gdevice.which;
                if (!Impl->Gamepads.contains(DeviceId))
                {
                    SDL_Gamepad* Gamepad = SDL_OpenGamepad(DeviceId);
                    if (Gamepad != nullptr)
                    {
                        const auto Id = SDL_GetGamepadID(Gamepad);
                        Impl->Gamepads.emplace(Id, Gamepad);
                        LoadGamepadState(Gamepad);
                        Events.Push({.Type = EventType::GamepadConnected, .Gamepad = Id});
                    }
                }
                break;
            }
            case SDL_EVENT_GAMEPAD_REMOVED:
            {
                const auto Id = WindowEvent.gdevice.which;
                const auto Gamepad = Impl->Gamepads.find(Id);
                if (Gamepad != Impl->Gamepads.end())
                {
                    SDL_CloseGamepad(Gamepad->second);
                    Impl->Gamepads.erase(Gamepad);
                    Impl->Input.DisconnectGamepad(Id);
                    Events.Push({.Type = EventType::GamepadDisconnected, .Gamepad = Id});
                }
                break;
            }
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            {
                const auto Axis = TranslateGamepadAxis(WindowEvent.gaxis.axis);
                if (Axis != GamepadAxis::Count && Impl->Gamepads.contains(WindowEvent.gaxis.which))
                {
                    const float Value = NormalizeGamepadAxis(Axis, WindowEvent.gaxis.value);
                    Impl->Input.SetGamepadAxis(WindowEvent.gaxis.which, Axis, Value);
                    Events.Push({.Type = EventType::GamepadAxisMoved,
                        .Gamepad = WindowEvent.gaxis.which, .Axis = Axis, .AxisValue = Value});
                }
                break;
            }
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            case SDL_EVENT_GAMEPAD_BUTTON_UP:
            {
                const auto Button = TranslateGamepadButton(WindowEvent.gbutton.button);
                if (Button != GamepadButton::Count && Impl->Gamepads.contains(WindowEvent.gbutton.which))
                {
                    const bool IsDown = WindowEvent.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
                    Impl->Input.SetGamepadButton(WindowEvent.gbutton.which, Button, IsDown);
                    Events.Push({.Type = IsDown ? EventType::GamepadButtonPressed : EventType::GamepadButtonReleased,
                        .Gamepad = WindowEvent.gbutton.which, .PadButton = Button});
                }
                break;
            }
            default:
                break;
            }
        }
        Impl->FrameEvents.clear();
        return Impl->Open;
    }

    const InputState& Window::GetInputState() const noexcept
    {
        static const InputState EmptyState;
        return Impl ? Impl->Input : EmptyState;
    }

    WindowSize Window::GetSize() const noexcept
    {
        if (!IsOpen())
        {
            return {};
        }
        WindowSize Size;
        if (!SDL_GetWindowSize(Impl->NativeWindow, &Size.Width, &Size.Height))
        {
            return {};
        }
        return Size;
    }

    bool Window::SetSize(int Width, int Height, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsOpen())
        {
            ErrorMessage = "Cannot resize a closed window.";
            return false;
        }
        if (Width <= 0 || Height <= 0)
        {
            ErrorMessage = "Window dimensions must be positive.";
            return false;
        }
        if (!SDL_SetWindowSize(Impl->NativeWindow, Width, Height))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        return true;
    }

    bool Window::SetTitle(const std::string& Title, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsOpen())
        {
            ErrorMessage = "Cannot change the title of a closed window.";
            return false;
        }
        if (Title.empty())
        {
            ErrorMessage = "Window title must not be empty.";
            return false;
        }
        if (!SDL_SetWindowTitle(Impl->NativeWindow, Title.c_str()))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        return true;
    }
}
