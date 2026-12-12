#include <Artnae/Renderer/OpenGLRenderer.hpp>
#include <Artnae/Math/Functions.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Artnae::Renderer
{
    namespace
    {
        template <typename Function>
        bool LoadFunction(Function& Output, const char* Name, std::string& ErrorMessage)
        {
            Output = reinterpret_cast<Function>(SDL_GL_GetProcAddress(Name));
            if (Output == nullptr)
            {
                ErrorMessage = std::string("OpenGL function is unavailable: ") + Name;
                return false;
            }
            return true;
        }

        struct OpenGLFunctions
        {
            using ViewportFunction = decltype(&glViewport);
            ViewportFunction Viewport = nullptr;
            decltype(&glClearColor) ClearColor = nullptr;
            decltype(&glClear) Clear = nullptr;
            decltype(&glEnable) Enable = nullptr;
            decltype(&glGetString) GetString = nullptr;
            PFNGLGENVERTEXARRAYSPROC GenVertexArrays = nullptr;
            PFNGLBINDVERTEXARRAYPROC BindVertexArray = nullptr;
            PFNGLDELETEVERTEXARRAYSPROC DeleteVertexArrays = nullptr;
            PFNGLGENBUFFERSPROC GenBuffers = nullptr;
            PFNGLBINDBUFFERPROC BindBuffer = nullptr;
            PFNGLBUFFERDATAPROC BufferData = nullptr;
            PFNGLDELETEBUFFERSPROC DeleteBuffers = nullptr;
            PFNGLENABLEVERTEXATTRIBARRAYPROC EnableVertexAttribArray = nullptr;
            PFNGLVERTEXATTRIBPOINTERPROC VertexAttribPointer = nullptr;
            PFNGLCREATESHADERPROC CreateShader = nullptr;
            PFNGLSHADERSOURCEPROC ShaderSource = nullptr;
            PFNGLCOMPILESHADERPROC CompileShader = nullptr;
            PFNGLGETSHADERIVPROC GetShaderiv = nullptr;
            PFNGLGETSHADERINFOLOGPROC GetShaderInfoLog = nullptr;
            PFNGLDELETESHADERPROC DeleteShader = nullptr;
            PFNGLCREATEPROGRAMPROC CreateProgram = nullptr;
            PFNGLATTACHSHADERPROC AttachShader = nullptr;
            PFNGLLINKPROGRAMPROC LinkProgram = nullptr;
            PFNGLGETPROGRAMIVPROC GetProgramiv = nullptr;
            PFNGLGETPROGRAMINFOLOGPROC GetProgramInfoLog = nullptr;
            PFNGLDELETEPROGRAMPROC DeleteProgram = nullptr;
            PFNGLUSEPROGRAMPROC UseProgram = nullptr;
            PFNGLGETUNIFORMLOCATIONPROC GetUniformLocation = nullptr;
            PFNGLUNIFORMMATRIX4FVPROC UniformMatrix4fv = nullptr;
            PFNGLUNIFORM4FPROC Uniform4f = nullptr;
            decltype(&glDrawArrays) DrawArrays = nullptr;
            decltype(&glDrawElements) DrawElements = nullptr;

            [[nodiscard]] bool Load(std::string& ErrorMessage)
            {
#define ARTNAE_LOAD_GL_FUNCTION(Member, Name) \
                if (!LoadFunction(Member, Name, ErrorMessage)) return false
                ARTNAE_LOAD_GL_FUNCTION(Viewport, "glViewport");
                ARTNAE_LOAD_GL_FUNCTION(ClearColor, "glClearColor");
                ARTNAE_LOAD_GL_FUNCTION(Clear, "glClear");
                ARTNAE_LOAD_GL_FUNCTION(Enable, "glEnable");
                ARTNAE_LOAD_GL_FUNCTION(GetString, "glGetString");
                ARTNAE_LOAD_GL_FUNCTION(GenVertexArrays, "glGenVertexArrays");
                ARTNAE_LOAD_GL_FUNCTION(BindVertexArray, "glBindVertexArray");
                ARTNAE_LOAD_GL_FUNCTION(DeleteVertexArrays, "glDeleteVertexArrays");
                ARTNAE_LOAD_GL_FUNCTION(GenBuffers, "glGenBuffers");
                ARTNAE_LOAD_GL_FUNCTION(BindBuffer, "glBindBuffer");
                ARTNAE_LOAD_GL_FUNCTION(BufferData, "glBufferData");
                ARTNAE_LOAD_GL_FUNCTION(DeleteBuffers, "glDeleteBuffers");
                ARTNAE_LOAD_GL_FUNCTION(EnableVertexAttribArray, "glEnableVertexAttribArray");
                ARTNAE_LOAD_GL_FUNCTION(VertexAttribPointer, "glVertexAttribPointer");
                ARTNAE_LOAD_GL_FUNCTION(CreateShader, "glCreateShader");
                ARTNAE_LOAD_GL_FUNCTION(ShaderSource, "glShaderSource");
                ARTNAE_LOAD_GL_FUNCTION(CompileShader, "glCompileShader");
                ARTNAE_LOAD_GL_FUNCTION(GetShaderiv, "glGetShaderiv");
                ARTNAE_LOAD_GL_FUNCTION(GetShaderInfoLog, "glGetShaderInfoLog");
                ARTNAE_LOAD_GL_FUNCTION(DeleteShader, "glDeleteShader");
                ARTNAE_LOAD_GL_FUNCTION(CreateProgram, "glCreateProgram");
                ARTNAE_LOAD_GL_FUNCTION(AttachShader, "glAttachShader");
                ARTNAE_LOAD_GL_FUNCTION(LinkProgram, "glLinkProgram");
                ARTNAE_LOAD_GL_FUNCTION(GetProgramiv, "glGetProgramiv");
                ARTNAE_LOAD_GL_FUNCTION(GetProgramInfoLog, "glGetProgramInfoLog");
                ARTNAE_LOAD_GL_FUNCTION(DeleteProgram, "glDeleteProgram");
                ARTNAE_LOAD_GL_FUNCTION(UseProgram, "glUseProgram");
                ARTNAE_LOAD_GL_FUNCTION(GetUniformLocation, "glGetUniformLocation");
                ARTNAE_LOAD_GL_FUNCTION(UniformMatrix4fv, "glUniformMatrix4fv");
                ARTNAE_LOAD_GL_FUNCTION(Uniform4f, "glUniform4f");
                ARTNAE_LOAD_GL_FUNCTION(DrawArrays, "glDrawArrays");
                ARTNAE_LOAD_GL_FUNCTION(DrawElements, "glDrawElements");
#undef ARTNAE_LOAD_GL_FUNCTION
                return true;
            }
        };

        GLuint CompileShader(OpenGLFunctions& GL, GLenum Type, const char* Source, std::string& ErrorMessage)
        {
            const GLuint Shader = GL.CreateShader(Type);
            if (Shader == 0)
            {
                ErrorMessage = "OpenGL could not allocate a shader object.";
                return 0;
            }

            GL.ShaderSource(Shader, 1, &Source, nullptr);
            GL.CompileShader(Shader);
            GLint Compiled = GL_FALSE;
            GL.GetShaderiv(Shader, GL_COMPILE_STATUS, &Compiled);
            if (Compiled == GL_FALSE)
            {
                GLint LogLength = 0;
                GL.GetShaderiv(Shader, GL_INFO_LOG_LENGTH, &LogLength);
                std::vector<GLchar> Log(static_cast<std::size_t>(std::max(LogLength, 1)), '\0');
                GL.GetShaderInfoLog(Shader, static_cast<GLsizei>(Log.size()), nullptr, Log.data());
                ErrorMessage = std::string("OpenGL shader compilation failed: ") + Log.data();
                GL.DeleteShader(Shader);
                return 0;
            }
            return Shader;
        }

        GLuint CreateShaderProgram(OpenGLFunctions& GL, OpenGLProfile Profile, std::string& ErrorMessage)
        {
            const char* VertexSource = Profile == OpenGLProfile::Embedded
                ? "#version 300 es\nprecision highp float;\n"
                  "layout(location=0) in vec3 Position;\n"
                  "layout(location=1) in vec4 Tint;\n"
                  "uniform mat4 Transform;\n"
                  "uniform vec4 MaterialTint;\n"
                  "out vec4 VertexTint;\n"
                  "void main(){ gl_Position = Transform * vec4(Position, 1.0); VertexTint = Tint; }\n"
                : "#version 330 core\n"
                  "layout(location=0) in vec3 Position;\n"
                  "layout(location=1) in vec4 Tint;\n"
                  "uniform mat4 Transform;\n"
                  "uniform vec4 MaterialTint;\n"
                  "out vec4 VertexTint;\n"
                  "void main(){ gl_Position = Transform * vec4(Position, 1.0); VertexTint = Tint; }\n";
            const char* FragmentSource = Profile == OpenGLProfile::Embedded
                ? "#version 300 es\nprecision highp float;\n"
                  "in vec4 VertexTint;\n"
                  "uniform vec4 MaterialTint;\n"
                  "out vec4 FragmentColor;\n"
                  "void main(){ FragmentColor = VertexTint * MaterialTint; }\n"
                : "#version 330 core\n"
                  "in vec4 VertexTint;\n"
                  "uniform vec4 MaterialTint;\n"
                  "out vec4 FragmentColor;\n"
                  "void main(){ FragmentColor = VertexTint * MaterialTint; }\n";

            const GLuint VertexShader = CompileShader(GL, GL_VERTEX_SHADER, VertexSource, ErrorMessage);
            if (VertexShader == 0)
            {
                return 0;
            }
            const GLuint FragmentShader = CompileShader(GL, GL_FRAGMENT_SHADER, FragmentSource, ErrorMessage);
            if (FragmentShader == 0)
            {
                GL.DeleteShader(VertexShader);
                return 0;
            }

            const GLuint Program = GL.CreateProgram();
            if (Program == 0)
            {
                ErrorMessage = "OpenGL could not allocate a shader program.";
                GL.DeleteShader(VertexShader);
                GL.DeleteShader(FragmentShader);
                return 0;
            }
            GL.AttachShader(Program, VertexShader);
            GL.AttachShader(Program, FragmentShader);
            GL.LinkProgram(Program);
            GL.DeleteShader(VertexShader);
            GL.DeleteShader(FragmentShader);

            GLint Linked = GL_FALSE;
            GL.GetProgramiv(Program, GL_LINK_STATUS, &Linked);
            if (Linked == GL_FALSE)
            {
                GLint LogLength = 0;
                GL.GetProgramiv(Program, GL_INFO_LOG_LENGTH, &LogLength);
                std::vector<GLchar> Log(static_cast<std::size_t>(std::max(LogLength, 1)), '\0');
                GL.GetProgramInfoLog(Program, static_cast<GLsizei>(Log.size()), nullptr, Log.data());
                ErrorMessage = std::string("OpenGL shader program linking failed: ") + Log.data();
                GL.DeleteProgram(Program);
                return 0;
            }
            return Program;
        }
    }

    struct OpenGLRenderer::Implementation
    {
        struct MeshBuffers
        {
            GLuint VertexArray = 0;
            GLuint VertexBuffer = 0;
            GLuint IndexBuffer = 0;
            GLsizei IndexCount = 0;
        };

        ~Implementation() { Release(); }

        void Release() noexcept
        {
            if (Context != nullptr)
            {
                if (NativeWindow != nullptr)
                {
                    (void)SDL_GL_MakeCurrent(NativeWindow, Context);
                }
                if (Buffer != 0 && GL.DeleteBuffers != nullptr)
                {
                    GL.DeleteBuffers(1, &Buffer);
                }
                for (auto& [Id, Mesh] : Meshes)
                {
                    (void)Id;
                    if (Mesh.IndexBuffer != 0) GL.DeleteBuffers(1, &Mesh.IndexBuffer);
                    if (Mesh.VertexBuffer != 0) GL.DeleteBuffers(1, &Mesh.VertexBuffer);
                    if (Mesh.VertexArray != 0) GL.DeleteVertexArrays(1, &Mesh.VertexArray);
                }
                Meshes.clear();
                if (VertexArray != 0 && GL.DeleteVertexArrays != nullptr)
                {
                    GL.DeleteVertexArrays(1, &VertexArray);
                }
                if (Program != 0 && GL.DeleteProgram != nullptr)
                {
                    GL.DeleteProgram(Program);
                }
                (void)SDL_GL_DestroyContext(Context);
                Context = nullptr;
            }
            NativeWindow = nullptr;
            Owner = nullptr;
        }

        SDL_Window* NativeWindow = nullptr;
        SDL_GLContext Context = nullptr;
        Platform::Window* Owner = nullptr;
        OpenGLFunctions GL;
        GLuint Program = 0;
        GLuint VertexArray = 0;
        GLuint Buffer = 0;
        GLint TransformUniform = -1;
        GLint MaterialTintUniform = -1;
        MeshId NextMeshId = 1;
        std::unordered_map<MeshId, MeshBuffers> Meshes;
        bool Ready = false;
    };

    static_assert(sizeof(Math::Vector3) == sizeof(float) * 3);
    static_assert(sizeof(Color) == sizeof(float) * 4);
    static_assert(sizeof(Vertex) == sizeof(float) * 7);
    static_assert(offsetof(Vertex, Position) == 0);
    static_assert(offsetof(Vertex, Tint) == sizeof(float) * 3);

    OpenGLRenderer::OpenGLRenderer() noexcept = default;
    OpenGLRenderer::~OpenGLRenderer() { Shutdown(); }
    OpenGLRenderer::OpenGLRenderer(OpenGLRenderer&& Other) noexcept
        : Impl(std::move(Other.Impl)), ViewProjection(Other.ViewProjection)
    {
        if (Impl && Impl->Owner != nullptr)
        {
            Impl->Owner->AttachedRenderer = this;
        }
    }

    OpenGLRenderer& OpenGLRenderer::operator=(OpenGLRenderer&& Other) noexcept
    {
        if (this != &Other)
        {
            Shutdown();
            Impl = std::move(Other.Impl);
            ViewProjection = Other.ViewProjection;
            if (Impl && Impl->Owner != nullptr)
            {
                Impl->Owner->AttachedRenderer = this;
            }
        }
        return *this;
    }

    bool OpenGLRenderer::Initialize(
        Platform::Window& Window,
        std::string& ErrorMessage,
        const OpenGLRendererDescription& Description)
    {
        ErrorMessage.clear();
        if (IsInitialized())
        {
            ErrorMessage = "OpenGL renderer is already initialized.";
            return false;
        }
        if (!Window.IsOpen() || !Window.HasGraphicsSurface())
        {
            ErrorMessage = "OpenGL renderer requires an open window with a graphics surface.";
            return false;
        }
        if (Window.AttachedRenderer != nullptr)
        {
            ErrorMessage = "Window already has an attached OpenGL renderer.";
            return false;
        }
        if (Description.MajorVersion < 3 || Description.MinorVersion < 0 || Description.DepthBits < 0 ||
            (Description.Profile == OpenGLProfile::Core && Description.MajorVersion == 3 &&
                Description.MinorVersion < 3) ||
            (Description.Profile != OpenGLProfile::Embedded && Description.Profile != OpenGLProfile::Core))
        {
            ErrorMessage = "OpenGL version or framebuffer depth request is invalid.";
            return false;
        }

        auto NewImplementation = std::make_unique<Implementation>();
        NewImplementation->Owner = &Window;
        NewImplementation->NativeWindow = static_cast<SDL_Window*>(Window.GetNativeHandle());

        const int Profile = Description.Profile == OpenGLProfile::Embedded
            ? SDL_GL_CONTEXT_PROFILE_ES
            : SDL_GL_CONTEXT_PROFILE_CORE;
        if (!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, Description.MajorVersion) ||
            !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, Description.MinorVersion) ||
            !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, Profile) ||
            !SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, Description.DepthBits) ||
            !SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }

        NewImplementation->Context = SDL_GL_CreateContext(NewImplementation->NativeWindow);
        if (NewImplementation->Context == nullptr)
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        if (!SDL_GL_MakeCurrent(NewImplementation->NativeWindow, NewImplementation->Context))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        if (!NewImplementation->GL.Load(ErrorMessage))
        {
            return false;
        }

        NewImplementation->Program = CreateShaderProgram(NewImplementation->GL, Description.Profile, ErrorMessage);
        if (NewImplementation->Program == 0)
        {
            return false;
        }
        NewImplementation->TransformUniform =
            NewImplementation->GL.GetUniformLocation(NewImplementation->Program, "Transform");
        NewImplementation->MaterialTintUniform =
            NewImplementation->GL.GetUniformLocation(NewImplementation->Program, "MaterialTint");
        if (NewImplementation->TransformUniform < 0 || NewImplementation->MaterialTintUniform < 0)
        {
            ErrorMessage = "OpenGL shader transform or material uniform was not found.";
            return false;
        }

        NewImplementation->GL.GenVertexArrays(1, &NewImplementation->VertexArray);
        NewImplementation->GL.GenBuffers(1, &NewImplementation->Buffer);
        if (NewImplementation->VertexArray == 0 || NewImplementation->Buffer == 0)
        {
            ErrorMessage = "OpenGL could not allocate renderer vertex resources.";
            return false;
        }

        NewImplementation->GL.BindVertexArray(NewImplementation->VertexArray);
        NewImplementation->GL.BindBuffer(GL_ARRAY_BUFFER, NewImplementation->Buffer);
        NewImplementation->GL.EnableVertexAttribArray(0);
        NewImplementation->GL.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
            static_cast<GLsizei>(sizeof(Vertex)), reinterpret_cast<const void*>(offsetof(Vertex, Position)));
        NewImplementation->GL.EnableVertexAttribArray(1);
        NewImplementation->GL.VertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE,
            static_cast<GLsizei>(sizeof(Vertex)), reinterpret_cast<const void*>(offsetof(Vertex, Tint)));
        NewImplementation->GL.Enable(GL_DEPTH_TEST);
        NewImplementation->Ready = true;
        Impl = std::move(NewImplementation);
        Window.AttachedRenderer = this;
        return true;
    }

    void OpenGLRenderer::Shutdown() noexcept
    {
        if (Impl && Impl->Owner != nullptr && Impl->Owner->AttachedRenderer == this)
        {
            Impl->Owner->AttachedRenderer = nullptr;
        }
        Impl.reset();
    }

    bool OpenGLRenderer::IsInitialized() const noexcept
    {
        return Impl && Impl->Ready;
    }

    std::string OpenGLRenderer::GetVersionString() const
    {
        if (!IsInitialized())
        {
            return {};
        }
        if (!SDL_GL_MakeCurrent(Impl->NativeWindow, Impl->Context))
        {
            return {};
        }
        const auto* Version = Impl->GL.GetString(GL_VERSION);
        return Version == nullptr ? std::string{} : reinterpret_cast<const char*>(Version);
    }

    bool OpenGLRenderer::SetSwapInterval(int Interval, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "OpenGL renderer is not initialized.";
            return false;
        }
        if (!SDL_GL_MakeCurrent(Impl->NativeWindow, Impl->Context) || !SDL_GL_SetSwapInterval(Interval))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        return true;
    }

    void OpenGLRenderer::SetViewProjection(const Math::Matrix4& ViewProjection) noexcept
    {
        this->ViewProjection = ViewProjection;
    }

    bool OpenGLRenderer::Clear(Color ClearColor, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "OpenGL renderer is not initialized.";
            return false;
        }
        if (!std::isfinite(ClearColor.Red) || !std::isfinite(ClearColor.Green) ||
            !std::isfinite(ClearColor.Blue) || !std::isfinite(ClearColor.Alpha))
        {
            ErrorMessage = "Clear color components must be finite.";
            return false;
        }
        if (!SDL_GL_MakeCurrent(Impl->NativeWindow, Impl->Context))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }

        int DrawableWidth = 0;
        int DrawableHeight = 0;
        SDL_GetWindowSizeInPixels(Impl->NativeWindow, &DrawableWidth, &DrawableHeight);
        Impl->GL.Viewport(0, 0, DrawableWidth, DrawableHeight);
        Impl->GL.ClearColor(
            std::clamp(ClearColor.Red, 0.0F, 1.0F),
            std::clamp(ClearColor.Green, 0.0F, 1.0F),
            std::clamp(ClearColor.Blue, 0.0F, 1.0F),
            std::clamp(ClearColor.Alpha, 0.0F, 1.0F));
        Impl->GL.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        return true;
    }

    bool OpenGLRenderer::DrawTriangles(
        std::span<const Vertex> Vertices,
        const Math::Matrix4& ModelTransform,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "OpenGL renderer is not initialized.";
            return false;
        }
        if (Vertices.empty())
        {
            return true;
        }
        if (Vertices.size() % 3 != 0 ||
            Vertices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()) ||
            Vertices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(Vertex))
        {
            ErrorMessage = "Triangle vertex data must contain complete triangles and fit OpenGL buffer limits.";
            return false;
        }
        if (!SDL_GL_MakeCurrent(Impl->NativeWindow, Impl->Context))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }

        const Math::Matrix4 Transform = Math::Multiply(ViewProjection, ModelTransform);
        Impl->GL.UseProgram(Impl->Program);
        Impl->GL.UniformMatrix4fv(Impl->TransformUniform, 1, GL_FALSE, Transform.Elements.data());
        Impl->GL.Uniform4f(Impl->MaterialTintUniform, 1.0F, 1.0F, 1.0F, 1.0F);
        Impl->GL.BindVertexArray(Impl->VertexArray);
        Impl->GL.BindBuffer(GL_ARRAY_BUFFER, Impl->Buffer);
        Impl->GL.BufferData(GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(Vertices.size_bytes()), Vertices.data(), GL_STREAM_DRAW);
        Impl->GL.DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(Vertices.size()));
        return true;
    }

    bool OpenGLRenderer::CreateMesh(const MeshDescription& Description, MeshId& Id,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        Id = 0;
        if (!IsInitialized())
        {
            ErrorMessage = "OpenGL renderer is not initialized.";
            return false;
        }
        if (Description.Vertices.empty() || Description.Indices.empty() || Description.Indices.size() % 3 != 0 ||
            Description.Indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()) ||
            Description.Vertices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(Vertex) ||
            Description.Indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) /
                sizeof(std::uint32_t))
        {
            ErrorMessage = "Indexed mesh data must contain vertices, complete triangles, and fit OpenGL limits.";
            return false;
        }
        for (const std::uint32_t Index : Description.Indices)
        {
            if (Index >= Description.Vertices.size())
            {
                ErrorMessage = "Mesh index refers to a vertex outside the supplied vertex array.";
                return false;
            }
        }
        if (!SDL_GL_MakeCurrent(Impl->NativeWindow, Impl->Context))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }

        Implementation::MeshBuffers Mesh;
        Mesh.IndexCount = static_cast<GLsizei>(Description.Indices.size());
        Impl->GL.GenVertexArrays(1, &Mesh.VertexArray);
        Impl->GL.GenBuffers(1, &Mesh.VertexBuffer);
        Impl->GL.GenBuffers(1, &Mesh.IndexBuffer);
        if (Mesh.VertexArray == 0 || Mesh.VertexBuffer == 0 || Mesh.IndexBuffer == 0)
        {
            if (Mesh.IndexBuffer != 0) Impl->GL.DeleteBuffers(1, &Mesh.IndexBuffer);
            if (Mesh.VertexBuffer != 0) Impl->GL.DeleteBuffers(1, &Mesh.VertexBuffer);
            if (Mesh.VertexArray != 0) Impl->GL.DeleteVertexArrays(1, &Mesh.VertexArray);
            ErrorMessage = "OpenGL could not allocate mesh buffers.";
            return false;
        }
        Impl->GL.BindVertexArray(Mesh.VertexArray);
        Impl->GL.BindBuffer(GL_ARRAY_BUFFER, Mesh.VertexBuffer);
        Impl->GL.BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(Description.Vertices.size_bytes()),
            Description.Vertices.data(), GL_STATIC_DRAW);
        Impl->GL.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, Mesh.IndexBuffer);
        Impl->GL.BufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(Description.Indices.size_bytes()),
            Description.Indices.data(), GL_STATIC_DRAW);
        Impl->GL.EnableVertexAttribArray(0);
        Impl->GL.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(Vertex)),
            reinterpret_cast<const void*>(offsetof(Vertex, Position)));
        Impl->GL.EnableVertexAttribArray(1);
        Impl->GL.VertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(Vertex)),
            reinterpret_cast<const void*>(offsetof(Vertex, Tint)));
        const MeshId NewId = Impl->NextMeshId++;
        Impl->Meshes.emplace(NewId, Mesh);
        Id = NewId;
        return true;
    }

    bool OpenGLRenderer::DestroyMesh(MeshId Id) noexcept
    {
        if (!IsInitialized() || Id == 0)
        {
            return false;
        }
        const auto Found = Impl->Meshes.find(Id);
        if (Found == Impl->Meshes.end())
        {
            return false;
        }
        if (!SDL_GL_MakeCurrent(Impl->NativeWindow, Impl->Context))
        {
            return false;
        }
        Impl->GL.DeleteBuffers(1, &Found->second.IndexBuffer);
        Impl->GL.DeleteBuffers(1, &Found->second.VertexBuffer);
        Impl->GL.DeleteVertexArrays(1, &Found->second.VertexArray);
        Impl->Meshes.erase(Found);
        return true;
    }

    bool OpenGLRenderer::DrawMesh(MeshId Id, const Math::Matrix4& ModelTransform,
        std::string& ErrorMessage, Color MaterialTint)
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "OpenGL renderer is not initialized.";
            return false;
        }
        if (!std::isfinite(MaterialTint.Red) || !std::isfinite(MaterialTint.Green) ||
            !std::isfinite(MaterialTint.Blue) || !std::isfinite(MaterialTint.Alpha))
        {
            ErrorMessage = "Material tint components must be finite.";
            return false;
        }
        const auto Found = Impl->Meshes.find(Id);
        if (Found == Impl->Meshes.end())
        {
            ErrorMessage = "Mesh identifier was not found in this renderer.";
            return false;
        }
        if (!SDL_GL_MakeCurrent(Impl->NativeWindow, Impl->Context))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        const Math::Matrix4 Transform = Math::Multiply(ViewProjection, ModelTransform);
        Impl->GL.UseProgram(Impl->Program);
        Impl->GL.UniformMatrix4fv(Impl->TransformUniform, 1, GL_FALSE, Transform.Elements.data());
        Impl->GL.Uniform4f(Impl->MaterialTintUniform, MaterialTint.Red, MaterialTint.Green,
            MaterialTint.Blue, MaterialTint.Alpha);
        Impl->GL.BindVertexArray(Found->second.VertexArray);
        Impl->GL.DrawElements(GL_TRIANGLES, Found->second.IndexCount, GL_UNSIGNED_INT, nullptr);
        return true;
    }

    bool OpenGLRenderer::Present(std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!IsInitialized())
        {
            ErrorMessage = "OpenGL renderer is not initialized.";
            return false;
        }
        if (!SDL_GL_MakeCurrent(Impl->NativeWindow, Impl->Context) ||
            !SDL_GL_SwapWindow(Impl->NativeWindow))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        return true;
    }
}
