#pragma once

#include <Artnae/Renderer/OpenGLRenderer.hpp>
#include <Artnae/Scene/Scene.hpp>

#include <span>
#include <string>

namespace Artnae::Renderer
{
    struct SceneRenderable
    {
        Scene::SceneObjectId Object = 0;
        MeshId Mesh = 0;
        TextureId Texture = 0;
        Color Tint{};
    };

    class SceneRenderer
    {
    public:
        [[nodiscard]] bool Draw(OpenGLRenderer& Renderer, const Scene::Scene& Scene,
            std::span<const SceneRenderable> Renderables, std::string& ErrorMessage) const;
    };
}
