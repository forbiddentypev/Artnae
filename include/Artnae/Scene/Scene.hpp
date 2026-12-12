#pragma once

#include <Artnae/Math/Matrix4.hpp>
#include <Artnae/Scene/SceneObject.hpp>

#include <memory>
#include <string>
#include <vector>

namespace Artnae::Scene
{
    class Scene
    {
    public:
        Scene();
        ~Scene();

        Scene(const Scene&) = delete;
        Scene& operator=(const Scene&) = delete;
        Scene(Scene&& Other) = delete;
        Scene& operator=(Scene&& Other) = delete;

        [[nodiscard]] bool CreateObject(const SceneObjectDescription& Description,
            SceneObjectId& Id, std::string& ErrorMessage);
        [[nodiscard]] bool DestroyObject(SceneObjectId Id);
        [[nodiscard]] bool SetParent(SceneObjectId Id, SceneObjectId Parent, std::string& ErrorMessage);
        [[nodiscard]] bool SetTransform(SceneObjectId Id, const SceneTransform& Transform,
            std::string& ErrorMessage);
        [[nodiscard]] bool GetObject(SceneObjectId Id, SceneObjectDescriptor& Object) const;
        [[nodiscard]] std::vector<SceneObjectDescriptor> GetObjects() const;
        [[nodiscard]] bool GetWorldTransform(SceneObjectId Id, Math::Matrix4& Transform,
            std::string& ErrorMessage) const;

    private:
        struct Implementation;
        std::unique_ptr<Implementation> Impl;
    };
}
