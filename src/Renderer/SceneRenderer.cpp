#include <Artnae/Renderer/SceneRenderer.hpp>

namespace Artnae::Renderer
{
    bool SceneRenderer::Draw(OpenGLRenderer& Renderer, const Scene::Scene& Scene,
        std::span<const SceneRenderable> Renderables, std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        if (!Renderer.IsInitialized())
        {
            ErrorMessage = "Scene rendering requires an initialized renderer.";
            return false;
        }
        for (const SceneRenderable& Renderable : Renderables)
        {
            Math::Matrix4 WorldTransform;
            if (Renderable.Object == 0 || !Scene.GetWorldTransform(Renderable.Object, WorldTransform, ErrorMessage))
            {
                if (ErrorMessage.empty()) ErrorMessage = "Scene renderable refers to an invalid object.";
                return false;
            }
            const bool Drawn = Renderable.Texture == 0
                ? Renderer.DrawMesh(Renderable.Mesh, WorldTransform, ErrorMessage, Renderable.Tint)
                : Renderer.DrawMesh(Renderable.Mesh, WorldTransform, Renderable.Texture,
                    ErrorMessage, Renderable.Tint);
            if (!Drawn) return false;
        }
        return true;
    }
}
