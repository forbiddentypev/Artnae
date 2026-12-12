#include <Artnae/Platform/Window.hpp>
#include <Artnae/Physics/PhysicsWorld.hpp>
#include <Artnae/Renderer/OpenGLRenderer.hpp>
#include <Artnae/Renderer/SceneRenderer.hpp>
#include <Artnae/Scene/Scene.hpp>
#include <Artnae/UI/Renderer.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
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
    const std::array<std::uint32_t, 3> Indices{0, 1, 2};
    Artnae::Renderer::MeshId Mesh = 0;
    if (!MovedRenderer.CreateMesh({Triangle, Indices}, Mesh, ErrorMessage) || Mesh == 0 ||
        !MovedRenderer.DrawMesh(Mesh, Artnae::Math::Matrix4{}, ErrorMessage,
            {0.7F, 0.8F, 0.9F, 1.0F}))
    {
        return 9;
    }
    Artnae::Resources::ModelResource ImportedModel;
    ImportedModel.Vertices = {
        {{-0.5F, -0.5F, 0.0F}, {0.0F, 0.0F}},
        {{0.5F, -0.5F, 0.0F}, {1.0F, 0.0F}},
        {{0.0F, 0.5F, 0.0F}, {0.5F, 1.0F}}};
    ImportedModel.Indices = {0, 1, 2};
    Artnae::Renderer::MeshId ImportedMesh = 0;
    if (!MovedRenderer.CreateMesh(ImportedModel, ImportedMesh, ErrorMessage) ||
        !MovedRenderer.DestroyMesh(ImportedMesh))
    {
        return 13;
    }
    Artnae::Scene::Scene Scene;
    Artnae::Scene::SceneObjectDescription SceneObject;
    SceneObject.Name = "RenderableObject";
    SceneObject.Transform.Position = {0.1F, 0.0F, 0.0F};
    Artnae::Scene::SceneObjectId SceneObjectId = 0;
    Artnae::Renderer::SceneRenderable Renderable;
    if (!Scene.CreateObject(SceneObject, SceneObjectId, ErrorMessage)) return 14;
    Renderable.Object = SceneObjectId;
    Renderable.Mesh = Mesh;
    Artnae::Renderer::SceneRenderer SceneSubmission;
    const std::array<Artnae::Renderer::SceneRenderable, 1> Renderables{Renderable};
    if (!SceneSubmission.Draw(MovedRenderer, Scene, Renderables, ErrorMessage)) return 15;
    Artnae::UI::Renderer UIRenderer;
    const Artnae::Math::Matrix4 PreviousProjection = MovedRenderer.GetViewProjection();
    if (!UIRenderer.BeginFrame(MovedRenderer, 64.0F, 64.0F, ErrorMessage) ||
        !UIRenderer.DrawRect({8.0F, 8.0F, 24.0F, 16.0F}, {0.2F, 0.4F, 0.8F, 0.5F}, ErrorMessage) ||
        !UIRenderer.Flush(ErrorMessage) ||
        MovedRenderer.GetViewProjection().Elements != PreviousProjection.Elements)
    {
        return 16;
    }
    if (!MovedRenderer.BeginOverlay(ErrorMessage) || MovedRenderer.BeginOverlay(ErrorMessage))
    {
        return 17;
    }
    MovedRenderer.EndOverlay();
    const std::array<std::byte, 4> Texel{std::byte{255}, std::byte{128}, std::byte{64}, std::byte{255}};
    Artnae::Renderer::TextureId Texture = 0;
    Artnae::Renderer::TextureId InvalidTexture = 0;
    Artnae::Resources::ImageResource ImportedImage;
    ImportedImage.Width = 1;
    ImportedImage.Height = 1;
    ImportedImage.Rgba8Pixels.assign(Texel.begin(), Texel.end());
    if (!MovedRenderer.CreateTexture(ImportedImage, Texture, ErrorMessage) || Texture == 0 ||
        !MovedRenderer.DrawMesh(Mesh, Artnae::Math::Matrix4{}, Texture, ErrorMessage) ||
        MovedRenderer.DrawMesh(Mesh, Artnae::Math::Matrix4{}, Texture + 1, ErrorMessage) ||
        ErrorMessage.empty() ||
        MovedRenderer.CreateTexture({0, 1, Texel}, InvalidTexture, ErrorMessage) ||
        !MovedRenderer.DestroyTexture(Texture))
    {
        return 12;
    }
    const std::array<std::uint32_t, 3> InvalidIndices{0, 1, 3};
    Artnae::Renderer::MeshId InvalidMesh = 0;
    if (MovedRenderer.CreateMesh({Triangle, InvalidIndices}, InvalidMesh, ErrorMessage) ||
        ErrorMessage.empty() || !MovedRenderer.DestroyMesh(Mesh) || MovedRenderer.DestroyMesh(Mesh))
    {
        return 10;
    }
    if (!MovedRenderer.CreateMesh({Triangle, Indices}, Mesh, ErrorMessage) ||
        MovedRenderer.DrawMesh(Mesh, Artnae::Math::Matrix4{}, ErrorMessage,
            {std::numeric_limits<float>::quiet_NaN(), 1.0F, 1.0F, 1.0F}) ||
        !MovedRenderer.DestroyMesh(Mesh))
    {
        return 11;
    }
    const std::array<Artnae::Renderer::Vertex, 2> IncompleteTriangle{};
    if (MovedRenderer.DrawTriangles(IncompleteTriangle, Artnae::Math::Matrix4{}, ErrorMessage) ||
        ErrorMessage.empty())
    {
        return 5;
    }
    Artnae::Physics::PhysicsWorld PhysicsWorld;
    Artnae::Physics::PhysicsWorldDescription PhysicsSettings;
    PhysicsSettings.Gravity = {};
    Artnae::Physics::RigidBodyId BodyId = 0;
    if (!PhysicsWorld.Initialize(PhysicsSettings, ErrorMessage) ||
        !PhysicsWorld.CreateRigidBody({}, BodyId, ErrorMessage) ||
        PhysicsWorld.Step(1.0 / 60.0, ErrorMessage) != 1)
    {
        return 7;
    }
    Artnae::Physics::RigidBodyTransform BodyTransform;
    if (!PhysicsWorld.GetTransform(BodyId, BodyTransform, ErrorMessage) ||
        BodyTransform.Position.X != 0.0F || BodyTransform.Position.Y != 0.0F || BodyTransform.Position.Z != 0.0F)
    {
        return 8;
    }
    Window.Close();
    if (MovedRenderer.IsInitialized())
    {
        return 6;
    }
    return 0;
}
