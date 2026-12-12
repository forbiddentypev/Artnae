#include <Artnae/Animation/TransformClip.hpp>
#include <Artnae/Animation/TransformPlayer.hpp>
#include <Artnae/Platform/ActionMap.hpp>
#include <Artnae/Scene/Scene.hpp>

#include <iostream>
#include <memory>
#include <string>
#include <utility>

int main()
{
    Artnae::Scene::Scene Scene;
    Artnae::Scene::SceneObjectDescription Description;
    Description.Name = "AnimatedObject";
    Artnae::Scene::SceneObjectId ObjectId = 0;
    std::string ErrorMessage;
    if (!Scene.CreateObject(Description, ObjectId, ErrorMessage))
    {
        std::cerr << ErrorMessage << '\n';
        return 1;
    }

    Artnae::Scene::SceneTransform Start;
    Artnae::Scene::SceneTransform End;
    End.Position = {5.0F, 0.0F, 0.0F};
    Artnae::Animation::TransformClip Clip;
    if (!Clip.SetKeyframes({{0.0, Start}, {1.0, End}}, ErrorMessage))
    {
        std::cerr << ErrorMessage << '\n';
        return 1;
    }
    auto SharedClip = std::make_shared<Artnae::Animation::TransformClip>(std::move(Clip));
    Artnae::Animation::TransformPlayer Player;
    if (!Player.Play(std::move(SharedClip), ObjectId, false, Scene, ErrorMessage) ||
        !Player.Update(Scene, 0.5, ErrorMessage))
    {
        std::cerr << ErrorMessage << '\n';
        return 1;
    }
    Artnae::Scene::SceneObjectDescriptor Current;
    if (!Scene.GetObject(ObjectId, Current))
    {
        std::cerr << "Could not read the animated scene object.\n";
        return 1;
    }

    Artnae::Platform::ActionMap Controls;
    if (!Controls.BindKey("Accelerate", Artnae::Platform::KeyCode::W) ||
        !Controls.BindGamepadAxis("Steer", Artnae::Platform::GamepadAxis::LeftX))
    {
        std::cerr << "Could not configure input actions.\n";
        return 1;
    }
    std::cout << "Scene object " << ObjectId << " animated at x=" << Current.Transform.Position.X
              << "; actions are ready for application input.\n";
    return 0;
}
