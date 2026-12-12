#include <Artnae/Core/Application.hpp>
#include <Artnae/Audio/AudioPlayer.hpp>
#include <Artnae/Animation/TransformClip.hpp>
#include <Artnae/Animation/TransformPlayer.hpp>
#include <Artnae/Core/ApplicationRunner.hpp>
#include <Artnae/Editor/PropertyInspector.hpp>
#include <Artnae/Math/Functions.hpp>
#include <Artnae/Physics/PhysicsWorld.hpp>
#include <Artnae/Physics/VehicleDynamics.hpp>
#include <Artnae/Platform/Window.hpp>
#include <Artnae/Platform/ActionMap.hpp>
#include <Artnae/Platform/InputState.hpp>
#include <Artnae/Renderer/Camera.hpp>
#include <Artnae/Resources/ResourceManager.hpp>
#include <Artnae/Script/TypeRegistry.hpp>
#include <Artnae/Scene/Scene.hpp>
#include <Artnae/Time/FixedStepScheduler.hpp>
#include <Artnae/Time/FrameTimer.hpp>
#include <Artnae/UI/ButtonInteraction.hpp>
#include <Artnae/UI/Layout.hpp>

#include <SDL3/SDL.h>

#include <cmath>
#include <cstdlib>
#include <any>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
    struct ReflectedSettings
    {
        std::string Name = "default";
        float Speed = 1.0F;
        Artnae::Math::Vector3 Position{};
        void SetSpeed(float NewSpeed) { Speed = NewSpeed; }
        [[nodiscard]] float ScaleSpeed(float Factor) const { return Speed * Factor; }
    };

    struct OtherReflectedType
    {
        float Value = 0.0F;
    };

    enum class ReflectedMode : std::uint8_t
    {
        Idle = 0,
        Driving = 1
    };

    int Failures = 0;

    void Check(bool Condition, std::string_view Message)
    {
        if (!Condition)
        {
            std::cerr << "FAIL: " << Message << '\n';
            ++Failures;
        }
    }

    class TestApplication final : public Artnae::Core::Application
    {
    public:
        bool OnInitialize() override
        {
            ++InitializeCount;
            return InitializeResult;
        }

        void OnUpdate(const Artnae::Core::ApplicationFrame& Frame) override
        {
            Check(std::isfinite(Frame.FrameDuration.Seconds) && Frame.FrameDuration.Seconds >= 0.0,
                "application receives a finite, non-negative frame duration");
            ++UpdateCount;
            if (ThrowOnUpdate)
            {
                throw std::runtime_error("test update failure");
            }
            if (WindowToClose != nullptr && static_cast<std::size_t>(UpdateCount) >= FramesToRun)
            {
                WindowToClose->Close();
            }
        }

        void OnShutdown() noexcept override
        {
            ++ShutdownCount;
        }

        bool InitializeResult = true;
        int InitializeCount = 0;
        int UpdateCount = 0;
        int ShutdownCount = 0;
        Artnae::Platform::Window* WindowToClose = nullptr;
        std::size_t FramesToRun = 0;
        bool ThrowOnUpdate = false;
    };

    void TestFrameTimer()
    {
        Artnae::Time::FrameTimer Timer;
        const auto FirstTick = Timer.Tick();
        const auto SecondTick = Timer.Tick();
        Check(std::isfinite(FirstTick.Seconds) && FirstTick.Seconds >= 0.0,
            "frame timer returns finite non-negative elapsed time");
        Check(std::isfinite(SecondTick.Seconds) && SecondTick.Seconds >= 0.0,
            "frame timer remains usable after a tick");
    }

    void TestFixedStepScheduler()
    {
        Artnae::Time::FixedStepScheduler Scheduler(0.01, 8);
        const auto First = Scheduler.Advance(0.025);
        Check(First.StepCount == 2, "scheduler produces all complete fixed steps");
        Check(std::abs(First.InterpolationAlpha - 0.5) < 1e-9,
            "scheduler reports the fractional remainder for interpolation");
        Check(First.DroppedDuration == 0.0, "scheduler retains time below the step limit");

        const auto Capped = Scheduler.Advance(1.0);
        Check(Capped.StepCount == 8, "scheduler caps work per frame");
        Check(Capped.DroppedDuration > 0.9, "scheduler reports discarded catch-up time");
        Check(Capped.InterpolationAlpha >= 0.0 && Capped.InterpolationAlpha < 1.0,
            "interpolation alpha remains in the half-open unit interval");

        Scheduler.Reset();
        Check(Scheduler.GetAccumulatedDuration() == 0.0, "reset clears accumulated time");

        Artnae::Time::FixedStepScheduler ExtremeScheduler(1e-308, 8);
        const auto Extreme = ExtremeScheduler.Advance(1e308);
        Check(Extreme.StepCount == 8 && std::isfinite(Extreme.DroppedDuration),
            "scheduler remains finite when the frame contains an unrepresentable step count");
        Check(std::isfinite(Extreme.InterpolationAlpha) && Extreme.InterpolationAlpha >= 0.0 &&
                Extreme.InterpolationAlpha < 1.0,
            "extreme frame durations preserve a valid interpolation alpha");
    }

    template <typename Function>
    void CheckThrows(Function&& Operation, std::string_view Message)
    {
        try
        {
            Operation();
            Check(false, Message);
        }
        catch (const std::invalid_argument&)
        {
        }
    }

    void TestFixedStepValidation()
    {
        CheckThrows([] { Artnae::Time::FixedStepScheduler Scheduler(0.0, 1); },
            "scheduler rejects a zero step duration");
        CheckThrows([] { Artnae::Time::FixedStepScheduler Scheduler(-0.01, 1); },
            "scheduler rejects a negative step duration");
        CheckThrows([] { Artnae::Time::FixedStepScheduler Scheduler(0.01, 0); },
            "scheduler rejects a zero step limit");

        Artnae::Time::FixedStepScheduler Scheduler(0.01, 4);
        CheckThrows([&Scheduler] { (void)Scheduler.Advance(-0.1); },
            "scheduler rejects negative frame duration");
        CheckThrows([&Scheduler] { (void)Scheduler.Advance(std::numeric_limits<double>::infinity()); },
            "scheduler rejects non-finite frame duration");
    }

    void TestPhysicsWorld()
    {
        Artnae::Physics::PhysicsWorld World;
        std::string ErrorMessage;
        Check(!World.Step(1.0 / 60.0, ErrorMessage) && !ErrorMessage.empty(),
            "physics world reports stepping before initialization");
        Check(World.Initialize({}, ErrorMessage), "physics world initializes with fixed-step defaults");

        Artnae::Physics::RigidBodyDescription FloorDescription;
        FloorDescription.Mass = 0.0F;
        FloorDescription.HalfExtents = {10.0F, 0.5F, 10.0F};
        FloorDescription.Position = {0.0F, -0.5F, 0.0F};
        Artnae::Physics::RigidBodyId FloorId = 0;
        Check(World.CreateRigidBody(FloorDescription, FloorId, ErrorMessage) && FloorId != 0,
            "physics world creates a static box body");

        Artnae::Physics::RigidBodyDescription BodyDescription;
        BodyDescription.Position = {0.0F, 3.0F, 0.0F};
        Artnae::Physics::RigidBodyId BodyId = 0;
        Check(World.CreateRigidBody(BodyDescription, BodyId, ErrorMessage) && BodyId != FloorId,
            "physics world creates a dynamic rigid body");
        Check(!World.SetLinearVelocity(FloorId, {0.0F, 1.0F, 0.0F}, ErrorMessage) && !ErrorMessage.empty(),
            "physics world rejects velocity on static bodies");
        Check(!World.ApplyCentralForce(FloorId, {1.0F, 0.0F, 0.0F}, ErrorMessage) && !ErrorMessage.empty(),
            "physics world rejects force on static bodies");
        Check(World.SetLinearVelocity(BodyId, {0.0F, 0.0F, 0.0F}, ErrorMessage),
            "physics world sets dynamic body velocity");
        Check(World.ApplyCentralForce(BodyId, {1.0F, 0.0F, 0.0F}, ErrorMessage),
            "physics world applies force to dynamic bodies");
        Check(World.Step(1.0, ErrorMessage) == 8,
            "physics world caps catch-up work at its configured substep limit");

        for (int Step = 0; Step < 180; ++Step)
        {
            (void)World.Step(1.0 / 60.0, ErrorMessage);
        }
        Artnae::Physics::RigidBodyTransform Transform;
        Check(World.GetTransform(BodyId, Transform, ErrorMessage), "physics world returns body transform");
        Check(std::isfinite(Transform.Position.Y) && Transform.Position.Y > 0.3F && Transform.Position.Y < 0.8F,
            "fixed-step rigid body settles on the floor");
        Check(!World.Step(std::numeric_limits<double>::quiet_NaN(), ErrorMessage) && !ErrorMessage.empty(),
            "physics world rejects non-finite frame duration");
        Check(World.DestroyRigidBody(BodyId) && !World.DestroyRigidBody(BodyId),
            "physics world destroys known bodies exactly once");
        World.Shutdown();
        Check(!World.IsInitialized(), "physics world shuts down cleanly");
    }

    void TestVehicleDynamics()
    {
        Artnae::Physics::PhysicsWorld World;
        Artnae::Physics::PhysicsWorldDescription WorldDescription;
        WorldDescription.Gravity = {};
        std::string ErrorMessage;
        Check(World.Initialize(WorldDescription, ErrorMessage), "vehicle test initializes physics");
        Artnae::Physics::RigidBodyId VehicleBody = 0;
        Check(World.CreateRigidBody({}, VehicleBody, ErrorMessage), "vehicle test creates a body");
        Artnae::Physics::VehicleDynamics Vehicle;
        Check(Vehicle.Apply(World, VehicleBody, {1.0F, 0.0F, 0.0F}, 1.0 / 60.0, ErrorMessage),
            "vehicle dynamics applies throttle force to its body");
        (void)World.Step(1.0 / 60.0, ErrorMessage);
        Artnae::Math::Vector3 Velocity;
        Check(World.GetLinearVelocity(VehicleBody, Velocity, ErrorMessage) && Velocity.Z < 0.0F,
            "vehicle throttle accelerates along the body's forward direction");
        Check(Vehicle.Apply(World, VehicleBody, {0.0F, 0.0F, 1.0F}, 1.0 / 60.0, ErrorMessage),
            "vehicle dynamics applies steering torque while moving");
        (void)World.Step(1.0 / 60.0, ErrorMessage);
        Artnae::Physics::RigidBodyTransform Transform;
        Check(World.GetTransform(VehicleBody, Transform, ErrorMessage) &&
                (std::abs(Transform.Rotation.Y) > 0.0F || std::abs(Transform.Rotation.W) < 1.0F),
            "vehicle steering changes the rigid body orientation");
        Artnae::Physics::VehicleDescription InvalidDescription;
        InvalidDescription.MaximumSteeringAngleRadians = 2.0F;
        Check(!Artnae::Physics::VehicleDynamics(InvalidDescription).Apply(
                World, VehicleBody, {}, 1.0 / 60.0, ErrorMessage) && !ErrorMessage.empty(),
            "vehicle dynamics rejects invalid configuration");
        World.Shutdown();
    }

    void TestReflectionRegistry()
    {
        Artnae::Script::TypeRegistry Registry;
        std::string ErrorMessage;
        const auto Type = Registry.RegisterType<ReflectedSettings>("Artnae.Tests.ReflectedSettings", ErrorMessage);
        Check(Type != 0 && ErrorMessage.empty(), "reflection registers an explicit stable type name");
        Check(Registry.RegisterProperty(Type, "Name", &ReflectedSettings::Name, ErrorMessage),
            "reflection registers a string property");
        Check(Registry.RegisterProperty(Type, "Speed", &ReflectedSettings::Speed, ErrorMessage),
            "reflection registers a numeric property");
        Check(Registry.RegisterProperty(Type, "Position", &ReflectedSettings::Position, ErrorMessage),
            "reflection registers a framework math property");
        Check(Registry.RegisterMethod(Type, "SetSpeed", &ReflectedSettings::SetSpeed, ErrorMessage) &&
                Registry.RegisterMethod(Type, "ScaleSpeed", &ReflectedSettings::ScaleSpeed, ErrorMessage),
            "reflection registers mutable and const methods");
        Check(Registry.RegisterTypeAttribute(Type, "Category", "Settings", ErrorMessage),
            "reflection attaches metadata attributes to types");
        Check(Registry.RegisterPropertyAttribute(Type, "Speed", "Units", "m/s", ErrorMessage),
            "reflection attaches metadata attributes to properties");
        Check(!Registry.RegisterProperty(Type, "Speed", &ReflectedSettings::Speed, ErrorMessage),
            "reflection rejects duplicate property names");

        auto Settings = std::make_shared<ReflectedSettings>();
        std::weak_ptr<ReflectedSettings> WeakSettings = Settings;
        auto Handle = Registry.CreateHandle(Settings, Type, ErrorMessage);
        Check(Handle.IsValid() && Handle.GetTypeId() == Type, "object handle records a registered reflected type");
        Settings.reset();
        Check(!WeakSettings.expired(), "reflected object handle keeps its instance alive");

        std::any Value;
        Check(Registry.ReadProperty(Handle, "Speed", Value, ErrorMessage) &&
                std::any_cast<float>(&Value) != nullptr && std::any_cast<float>(Value) == 1.0F,
            "reflection safely reads a typed property");
        Check(Registry.WriteProperty(Handle, "Speed", std::any(42.0F), ErrorMessage),
            "reflection safely writes a matching property value");
        Check(!Registry.WriteProperty(Handle, "Speed", std::any(42.0), ErrorMessage) && !ErrorMessage.empty(),
            "reflection rejects a mismatched property value type");
        Check(Registry.InvokeMethod(Handle, "SetSpeed", {std::any(3.0F)}, Value, ErrorMessage) &&
                Registry.ReadProperty(Handle, "Speed", Value, ErrorMessage) && std::any_cast<float>(Value) == 3.0F,
            "reflection invokes methods that update the instance");
        Check(Registry.InvokeMethod(Handle, "ScaleSpeed", {std::any(2.0F)}, Value, ErrorMessage) &&
                std::any_cast<float>(Value) == 6.0F,
            "reflection returns values from const methods");
        Check(!Registry.InvokeMethod(Handle, "ScaleSpeed", {std::any(2)}, Value, ErrorMessage) &&
                !ErrorMessage.empty(),
            "reflection rejects method arguments with mismatched exact types");
        Check(Registry.ReadProperty(Handle, "Position", Value, ErrorMessage) &&
                std::any_cast<Artnae::Math::Vector3>(&Value) != nullptr,
            "reflection reads Artnae-owned structured values");

        Artnae::Editor::PropertyInspector Inspector(Registry);
        Check(Inspector.Inspect(Handle, ErrorMessage) && Inspector.GetRows().size() == 3,
            "editor inspector builds property rows from reflected object metadata");
        Check(Inspector.SetValue("Speed", std::any(4.0F), ErrorMessage) &&
                std::any_cast<float>(Inspector.GetRows()[1].Value) == 4.0F,
            "editor inspector writes and refreshes reflected property values");
        Inspector.Clear();
        Check(Inspector.GetRows().empty() && !Inspector.SetValue("Speed", std::any(1.0F), ErrorMessage),
            "editor inspector clears its selected object safely");

        Artnae::Script::TypeDescriptor Descriptor;
        Check(Registry.FindType(Type, Descriptor) && Descriptor.Name == "Artnae.Tests.ReflectedSettings" &&
                Descriptor.Properties.size() == 3 && Descriptor.Attributes.size() == 1 &&
                Descriptor.Properties[1].Attributes.size() == 1 && Descriptor.Methods.size() == 2,
            "reflection exposes stable type and property metadata");
        Check(Registry.GetTypes().size() == 1, "reflection enumerates registered types deterministically");

        const auto Mode = Registry.RegisterEnum<ReflectedMode>("Artnae.Tests.ReflectedMode", ErrorMessage);
        Check(Mode != 0 && Registry.RegisterEnumValue(Mode, "Idle", ReflectedMode::Idle, ErrorMessage) &&
                Registry.RegisterEnumValue(Mode, "Driving", ReflectedMode::Driving, ErrorMessage),
            "reflection registers enum names and values");
        Check(Registry.RegisterEnumAttribute(Mode, "Category", "Movement", ErrorMessage) &&
                Registry.RegisterEnumValueAttribute(Mode, "Driving", "DisplayName", "Driving", ErrorMessage),
            "reflection attaches metadata to enums and enum values");
        Artnae::Script::EnumDescriptor EnumMetadata;
        Check(Registry.FindEnum(Mode, EnumMetadata) && EnumMetadata.Values.size() == 2 &&
                !EnumMetadata.Values[1].IsSigned && EnumMetadata.Values[1].UnsignedValue == 1 &&
                EnumMetadata.Attributes.size() == 1 && EnumMetadata.Values[1].Attributes.size() == 1,
            "reflection exposes enum values and attributes");
        Check(Registry.GetEnums().size() == 1, "reflection enumerates registered enums deterministically");

        auto Other = std::make_shared<OtherReflectedType>();
        Check(!Registry.CreateHandle(Other, Type, ErrorMessage).IsValid() && !ErrorMessage.empty(),
            "reflection rejects handles whose native type does not match metadata");
        Handle = {};
        Check(WeakSettings.expired(), "reflected instance lifetime ends when its final handle is released");
    }

    void TestSceneHierarchy()
    {
        Artnae::Scene::Scene Scene;
        std::string ErrorMessage;
        Artnae::Scene::SceneObjectDescription ParentDescription;
        ParentDescription.Name = "Root";
        ParentDescription.Transform.Position = {2.0F, 0.0F, 0.0F};
        Artnae::Scene::SceneObjectId ParentId = 0;
        Check(Scene.CreateObject(ParentDescription, ParentId, ErrorMessage) && ParentId != 0,
            "scene creates a named root object");

        Artnae::Scene::SceneObjectDescription ChildDescription;
        ChildDescription.Name = "Child";
        ChildDescription.Transform.Position = {0.0F, 3.0F, 0.0F};
        Artnae::Scene::SceneObjectId ChildId = 0;
        Check(Scene.CreateObject(ChildDescription, ChildId, ErrorMessage), "scene creates a child object");
        Check(Scene.SetParent(ChildId, ParentId, ErrorMessage), "scene parents one object beneath another");

        Artnae::Scene::SceneObjectDescription GrandchildDescription;
        GrandchildDescription.Name = "Grandchild";
        Artnae::Scene::SceneObjectId GrandchildId = 0;
        Check(Scene.CreateObject(GrandchildDescription, GrandchildId, ErrorMessage),
            "scene creates a nested object");
        Check(Scene.SetParent(GrandchildId, ChildId, ErrorMessage), "scene builds a nested hierarchy");
        Check(!Scene.SetParent(ParentId, GrandchildId, ErrorMessage) && !ErrorMessage.empty(),
            "scene rejects hierarchy cycles");

        Artnae::Math::Matrix4 WorldTransform;
        Check(Scene.GetWorldTransform(ChildId, WorldTransform, ErrorMessage),
            "scene calculates parented world transforms");
        const auto WorldPosition = Artnae::Math::TransformPoint(WorldTransform, {});
        Check(std::abs(WorldPosition.X - 2.0F) < 0.0001F && std::abs(WorldPosition.Y - 3.0F) < 0.0001F,
            "scene composes parent and local translations");
        Check(Scene.GetObjects().size() == 3, "scene enumerates objects in deterministic ID order");
        Check(Scene.DestroyObject(ChildId) && !Scene.DestroyObject(ChildId),
            "scene destroys an object and its descendants once");
        Artnae::Scene::SceneObjectDescriptor Object;
        Check(!Scene.GetObject(GrandchildId, Object), "destroying a parent removes its subtree");
        Check(Scene.GetObject(ParentId, Object) && Object.Name == "Root",
            "destroying a child subtree preserves the parent");

        Artnae::Scene::SceneObjectDescription InvalidDescription;
        InvalidDescription.Name = "Invalid";
        InvalidDescription.Transform.Rotation = {0.0F, 0.0F, 0.0F, 0.0F};
        Artnae::Scene::SceneObjectId InvalidId = 0;
        Check(!Scene.CreateObject(InvalidDescription, InvalidId, ErrorMessage) && !ErrorMessage.empty(),
            "scene rejects invalid transform rotations");
    }

    void TestResourceManager()
    {
        const auto Root = std::filesystem::temp_directory_path() / "ArtnaeResourceManagerTests";
        std::error_code FileError;
        std::filesystem::remove_all(Root, FileError);
        std::filesystem::create_directories(Root / "assets", FileError);
        Check(!FileError, "resource test creates a temporary asset directory");
        {
            std::ofstream Output(Root / "assets" / "data.bin", std::ios::binary);
            const char Payload[] = {'A', '\0', 'B'};
            Output.write(Payload, sizeof(Payload));
        }
        {
            std::ofstream Output(Root / "assets" / "tiny.ppm", std::ios::binary);
            Output << "P6\n2 1\n255\n";
            const unsigned char Pixels[] = {255, 0, 0, 0, 255, 0};
            Output.write(reinterpret_cast<const char*>(Pixels), sizeof(Pixels));
        }
        {
            constexpr std::array<unsigned char, 68> Png{
                0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a,
                0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52,
                0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
                0x08, 0x06, 0x00, 0x00, 0x00, 0x1f, 0x15, 0xc4, 0x89,
                0x00, 0x00, 0x00, 0x0b, 0x49, 0x44, 0x41, 0x54,
                0x78, 0x9c, 0x63, 0x60, 0x00, 0x02, 0x00, 0x00,
                0x05, 0x00, 0x01, 0xa5, 0xf6, 0x45, 0x40,
                0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44,
                0xae, 0x42, 0x60, 0x82};
            std::ofstream Output(Root / "assets" / "tiny.png", std::ios::binary);
            Output.write(reinterpret_cast<const char*>(Png.data()),
                static_cast<std::streamsize>(Png.size()));
        }
        {
            std::ofstream Output(Root / "assets" / "quad.obj", std::ios::binary);
            Output << "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\n"
                      "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n"
                      "f -4/1 -3/2 -2/3 -1/4\n";
        }
        {
            std::ofstream Output(Root / "assets" / "triangle.ply", std::ios::binary);
            Output << "ply\nformat ascii 1.0\n"
                      "element vertex 3\nproperty float x\nproperty float y\nproperty float z\n"
                      "element face 1\nproperty list uchar int vertex_indices\n"
                      "end_header\n0 0 0\n1 0 0\n0 1 0\n3 0 1 2\n";
        }

        Artnae::Resources::ResourceManager Resources;
        std::string ErrorMessage;
        Check(Resources.SetRoot(Root, ErrorMessage), "resource manager accepts an existing root directory");
        const auto Loaded = Resources.LoadBinary("assets/data.bin", ErrorMessage);
        Check(Loaded && Loaded->Data.size() == 3 && Loaded->Data[0] == std::byte{'A'} &&
                Loaded->Data[1] == std::byte{0} && Loaded->Data[2] == std::byte{'B'},
            "resource manager reads binary files without changing their contents");
        Check(Resources.LoadBinary("assets/data.bin", ErrorMessage) == Loaded,
            "resource manager reuses a live cached resource handle");
        Check(!Resources.LoadBinary("../outside.bin", ErrorMessage) && !ErrorMessage.empty(),
            "resource manager rejects paths outside its root");
        Check(!Resources.LoadBinary("missing.bin", ErrorMessage) && !ErrorMessage.empty(),
            "resource manager reports missing files");
        const auto Image = Resources.LoadImage("assets/tiny.ppm", ErrorMessage);
        Check(Image && Image->Width == 2 && Image->Height == 1 && Image->Rgba8Pixels.size() == 8 &&
                Image->Rgba8Pixels[0] == std::byte{255} && Image->Rgba8Pixels[1] == std::byte{0} &&
                Image->Rgba8Pixels[4] == std::byte{0} && Image->Rgba8Pixels[5] == std::byte{255},
            "resource manager decodes binary PPM images to cached RGBA8 data");
        Check(Resources.LoadImage("assets/tiny.ppm", ErrorMessage) == Image,
            "resource manager reuses a live decoded image handle");
        const auto Png = Resources.LoadImage("assets/tiny.png", ErrorMessage);
        Check(Png && Png->Width == 1 && Png->Height == 1 && Png->Rgba8Pixels.size() == 4,
            "resource manager decodes PNG images through the image importer");
        const auto Model = Resources.LoadModel("assets/quad.obj", ErrorMessage);
        Check(Model && Model->Vertices.size() == 4 && Model->Indices.size() == 6 &&
                Model->Vertices[2].Position.X == 1.0F && Model->Vertices[2].TextureCoordinates[0] == 1.0F,
            "resource manager triangulates OBJ faces with relative indices and texture coordinates");
        Check(Resources.LoadModel("assets/quad.obj", ErrorMessage) == Model,
            "resource manager reuses a live decoded model handle");
        const auto Ply = Resources.LoadModel("assets/triangle.ply", ErrorMessage);
        Check(Ply && Ply->Vertices.size() == 3 && Ply->Indices.size() == 3,
            "resource manager imports non-OBJ triangle meshes");
        Resources.ClearExpired();
        std::filesystem::remove_all(Root, FileError);
    }

    void TestPerspectiveCamera()
    {
        Artnae::Renderer::PerspectiveCamera Camera;
        Artnae::Math::Matrix4 ViewProjection;
        std::string ErrorMessage;
        Check(Camera.GetViewProjection(ViewProjection, ErrorMessage) && ErrorMessage.empty(),
            "perspective camera builds a view-projection matrix");
        Check(std::isfinite(ViewProjection.At(0, 0)) && ViewProjection.At(3, 2) < 0.0F,
            "perspective camera returns a finite OpenGL projection");
        Camera.AspectRatio = 0.0F;
        Check(!Camera.GetViewProjection(ViewProjection, ErrorMessage) && !ErrorMessage.empty(),
            "perspective camera rejects invalid projection settings");
    }

    void TestActionMap()
    {
        Artnae::Platform::ActionMap Actions;
        Artnae::Platform::InputState Input;
        Check(Actions.BindKey("Accelerate", Artnae::Platform::KeyCode::W) &&
                Actions.BindKey("Accelerate", Artnae::Platform::KeyCode::Up) &&
                Actions.BindGamepadAxis("Steer", Artnae::Platform::GamepadAxis::LeftX),
            "action map binds keyboard and gamepad controls");
        Check(Actions.GetValue("Accelerate", Input) == 0.0F && Actions.GetValue("Unknown", Input) == 0.0F,
            "action map returns neutral values for released or unbound controls");
        Check(!Actions.BindKey("", Artnae::Platform::KeyCode::W) &&
                !Actions.BindKey("Invalid", Artnae::Platform::KeyCode::Count) &&
                !Actions.BindGamepadAxis("Invalid", Artnae::Platform::GamepadAxis::Count),
            "action map rejects invalid bindings");
        Actions.Clear("Accelerate");
        Check(Actions.GetValue("Accelerate", Input) == 0.0F,
            "action map clears named bindings");
    }

    void TestTransformClip()
    {
        Artnae::Animation::TransformClip Clip;
        std::string ErrorMessage;
        Artnae::Scene::SceneTransform First;
        Artnae::Scene::SceneTransform Last;
        Last.Position = {10.0F, 0.0F, 0.0F};
        Last.Scale = {3.0F, 3.0F, 3.0F};
        const std::vector<Artnae::Animation::TransformKeyframe> Keys{{0.0, First}, {2.0, Last}};
        Check(Clip.SetKeyframes(Keys, ErrorMessage) && Clip.GetDuration() == 2.0,
            "transform clip accepts ordered keyframes and reports duration");
        Artnae::Scene::SceneTransform Sample;
        Check(Clip.Sample(1.0, false, Sample, ErrorMessage) && Sample.Position.X == 5.0F &&
                Sample.Scale.X == 2.0F,
            "transform clip interpolates position and scale");
        Check(Clip.Sample(2.5, true, Sample, ErrorMessage) && Sample.Position.X == 2.5F,
            "transform clip wraps time when looping");
        Check(Clip.Sample(3.0, false, Sample, ErrorMessage) && Sample.Position.X == 10.0F,
            "transform clip clamps time when not looping");
        Check(!Clip.SetKeyframes({{1.0, First}, {1.0, Last}}, ErrorMessage) && !ErrorMessage.empty(),
            "transform clip rejects duplicate keyframe times");

        Artnae::Scene::Scene Scene;
        Artnae::Scene::SceneObjectId Object = 0;
        Artnae::Scene::SceneObjectDescription ObjectDescription;
        ObjectDescription.Name = "Animated object";
        Check(Scene.CreateObject(ObjectDescription, Object, ErrorMessage),
            "animation test creates a scene object");
        auto SharedClip = std::make_shared<Artnae::Animation::TransformClip>(Clip);
        Artnae::Animation::TransformPlayer Player;
        Check(Player.Play(SharedClip, Object, false, Scene, ErrorMessage),
            "transform player starts a clip on an existing object");
        Check(Player.Update(Scene, 0.5, ErrorMessage) && Player.IsPlaying(),
            "transform player advances an active clip");
        Artnae::Scene::SceneObjectDescriptor ObjectState;
        Check(Scene.GetObject(Object, ObjectState) && ObjectState.Transform.Position.X == 2.5F,
            "transform player applies sampled transforms to scene objects");
        Check(Player.Update(Scene, 2.0, ErrorMessage) && !Player.IsPlaying(),
            "non-looping transform player applies its final pose and stops");
        Check(Scene.GetObject(Object, ObjectState) && ObjectState.Transform.Position.X == 10.0F,
            "transform player preserves the final clip pose after completion");
    }

    void TestAudioClip()
    {
        std::string ErrorMessage;
        const auto Clip = Artnae::Audio::AudioClip::Create({0.0F, 0.5F, -0.5F, 0.0F}, ErrorMessage);
        Check(Clip && Clip->Samples.size() == 4 && ErrorMessage.empty(),
            "audio clip accepts finite interleaved stereo samples");
        Check(!Artnae::Audio::AudioClip::Create({0.0F}, ErrorMessage) && !ErrorMessage.empty(),
            "audio clip rejects incomplete stereo frames");
        Check(!Artnae::Audio::AudioClip::Create({0.0F, std::numeric_limits<float>::infinity()}, ErrorMessage),
            "audio clip rejects non-finite samples");
        std::vector<std::byte> Wav;
        const auto AppendText = [&Wav](std::string_view Text)
        {
            for (const char Character : Text) Wav.push_back(static_cast<std::byte>(Character));
        };
        const auto Append16 = [&Wav](std::uint16_t Value)
        {
            Wav.push_back(static_cast<std::byte>(Value & 0xffU));
            Wav.push_back(static_cast<std::byte>((Value >> 8U) & 0xffU));
        };
        const auto Append32 = [&Wav](std::uint32_t Value)
        {
            for (unsigned Shift = 0; Shift < 32; Shift += 8)
                Wav.push_back(static_cast<std::byte>((Value >> Shift) & 0xffU));
        };
        AppendText("RIFF"); Append32(40); AppendText("WAVE");
        AppendText("fmt "); Append32(16); Append16(1); Append16(1); Append32(24000);
        Append32(48000); Append16(2); Append16(16);
        AppendText("data"); Append32(4); Append16(0); Append16(16384);
        const auto Decoded = Artnae::Audio::AudioClip::DecodeWav(Wav, ErrorMessage);
        Check(Decoded && Decoded->Samples.size() == 8 && std::abs(Decoded->Samples[2] - 0.25F) < 1.0e-5F &&
                Decoded->Samples[4] == 0.5F && Decoded->Samples[5] == 0.5F,
            "WAV decoder converts mono PCM16 and resamples it to stereo 48 kHz");
        Check(!Artnae::Audio::AudioClip::DecodeWav({}, ErrorMessage) && !ErrorMessage.empty(),
            "WAV decoder rejects invalid headers");
        Artnae::Audio::AudioPlayer Player;
        Check(!Player.Play(Clip, false, ErrorMessage) && !ErrorMessage.empty(),
            "audio player reports playback before initialization");
        Check(Player.Initialize(ErrorMessage) && Player.Play(Clip, true, ErrorMessage) && Player.IsInitialized(),
            "audio player initializes a device and starts a PCM clip");
        Artnae::Audio::PlaybackId FirstVoice = 0;
        Artnae::Audio::PlaybackId SecondVoice = 0;
        Check(Player.SetListenerPosition({}) && Player.SetListenerRight({0.0F, 0.0F, 2.0F}) &&
                !Player.SetListenerRight({}) &&
                Player.PlayVoice(Clip, true, 0.7F, {-2.0F, 0.0F, 0.0F}, FirstVoice, ErrorMessage) &&
                Player.PlayVoice(Clip, false, 0.4F, {3.0F, 0.0F, 0.0F}, SecondVoice, ErrorMessage) &&
                FirstVoice != SecondVoice && Player.SetVoicePosition(FirstVoice, {-1.0F, 0.0F, 0.0F}),
            "audio player mixes multiple voices with listener-relative positions");
        Check(Player.StopVoice(FirstVoice) && !Player.StopVoice(FirstVoice),
            "audio player stops an individual voice once");
        Player.Stop();
        Player.Shutdown();
        Check(!Player.IsInitialized(), "audio player stops and releases its device");
    }

    void TestUILayout()
    {
        const std::array<float, 2> Extents{30.0F, 40.0F};
        std::vector<Artnae::UI::Rect> Children;
        std::string ErrorMessage;
        Check(Artnae::UI::ArrangeStack({10.0F, 20.0F, 100.0F, 60.0F}, Extents,
                Artnae::UI::StackDirection::Horizontal, 5.0F, 5.0F, Children, ErrorMessage) &&
                Children.size() == 2 && Children[0].X == 15.0F && Children[1].X == 50.0F &&
                Children[0].Height == 50.0F,
            "UI stack layout arranges padded horizontal children deterministically");
        Check(!Artnae::UI::ArrangeStack({0.0F, 0.0F, 10.0F, 10.0F}, Extents,
                Artnae::UI::StackDirection::Vertical, 1.0F, 2.0F, Children, ErrorMessage) &&
                !ErrorMessage.empty(),
            "UI stack layout rejects children that exceed their bounds");
        Artnae::Platform::InputState Input;
        Artnae::UI::ButtonInteraction Button;
        Button.Update({5.0F, 5.0F, 20.0F, 20.0F}, Input);
        Check(!Button.IsHovered() && !Button.IsPressed() && !Button.WasClicked(),
            "UI button interaction begins in a neutral state");
    }

    void TestApplicationRunner()
    {
        Artnae::Platform::Window Window;
        std::string ErrorMessage;
        Artnae::Platform::WindowDescription Description;
        Description.Width = 320;
        Description.Height = 240;
        Check(Window.Create(Description, ErrorMessage), "platform backend creates a resizable window");
        Check(Window.IsOpen(), "created window reports open");
        Check(Window.GetId() != 0, "created window has a nonzero framework window identifier");
        const auto InitialSize = Window.GetSize();
        Check(InitialSize.Width == 320 && InitialSize.Height == 240,
            "window reports its logical dimensions");
        Check(Window.SetTitle("Artnae test window", ErrorMessage), "window title can be changed");
        Check(Window.SetSize(640, 480, ErrorMessage), "window can be resized");
        const auto Resized = Window.GetSize();
        Check(Resized.Width == 640 && Resized.Height == 480,
            "window reports the updated dimensions");
        Check(!Window.SetSize(0, 100, ErrorMessage) && !ErrorMessage.empty(),
            "window rejects invalid resize requests with an error message");

        SDL_Event KeyDown{};
        KeyDown.type = SDL_EVENT_KEY_DOWN;
        KeyDown.key.windowID = Window.GetId();
        KeyDown.key.scancode = SDL_SCANCODE_W;
        KeyDown.key.down = true;
        Check(SDL_PushEvent(&KeyDown), "SDL accepts a synthetic key press for input testing");
        Artnae::Platform::EventQueue InputEvents;
        Check(Window.PollEvents(InputEvents), "window stays open while processing input");
        Check(Window.GetInputState().IsKeyDown(Artnae::Platform::KeyCode::W) &&
                Window.GetInputState().WasKeyPressed(Artnae::Platform::KeyCode::W),
            "key press updates both held and per-frame input state");
        bool SawKeyEvent = false;
        for (const auto& Event : InputEvents.GetEvents())
        {
            SawKeyEvent |= Event.Type == Artnae::Platform::EventType::KeyPressed &&
                Event.Key == Artnae::Platform::KeyCode::W;
        }
        Check(SawKeyEvent, "window translates key press into an Artnae event");

        SDL_Event KeyUp{};
        KeyUp.type = SDL_EVENT_KEY_UP;
        KeyUp.key.windowID = Window.GetId();
        KeyUp.key.scancode = SDL_SCANCODE_W;
        Check(SDL_PushEvent(&KeyUp), "SDL accepts a synthetic key release for input testing");
        Check(Window.PollEvents(InputEvents), "window stays open while processing key release");
        Check(!Window.GetInputState().IsKeyDown(Artnae::Platform::KeyCode::W) &&
                Window.GetInputState().WasKeyReleased(Artnae::Platform::KeyCode::W),
            "key release clears held state and sets the release edge");

        SDL_Event MouseMove{};
        MouseMove.type = SDL_EVENT_MOUSE_MOTION;
        MouseMove.motion.windowID = Window.GetId();
        MouseMove.motion.x = 50.0F;
        MouseMove.motion.y = 75.0F;
        MouseMove.motion.xrel = 4.0F;
        MouseMove.motion.yrel = -2.0F;
        Check(SDL_PushEvent(&MouseMove), "SDL accepts a synthetic mouse motion for input testing");
        Check(Window.PollEvents(InputEvents), "window stays open while processing mouse motion");
        Check(Window.GetInputState().GetMouseX() == 50.0F &&
                Window.GetInputState().GetMouseY() == 75.0F &&
                Window.GetInputState().GetMouseDeltaX() == 4.0F &&
                Window.GetInputState().GetMouseDeltaY() == -2.0F,
            "mouse position and per-frame motion are translated");

        SDL_Event MouseDown{};
        MouseDown.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        MouseDown.button.windowID = Window.GetId();
        MouseDown.button.button = SDL_BUTTON_LEFT;
        MouseDown.button.down = true;
        Check(SDL_PushEvent(&MouseDown), "SDL accepts a synthetic mouse button press");
        Check(Window.PollEvents(InputEvents), "window stays open while processing a mouse button press");
        Check(Window.GetInputState().IsMouseButtonDown(Artnae::Platform::MouseButton::Left) &&
                Window.GetInputState().WasMouseButtonPressed(Artnae::Platform::MouseButton::Left),
            "mouse button press updates held and per-frame state");

        SDL_Event FocusLost{};
        FocusLost.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        FocusLost.window.windowID = Window.GetId();
        Check(SDL_PushEvent(&FocusLost), "SDL accepts a synthetic focus-loss event");
        Check(Window.PollEvents(InputEvents), "focus loss does not close the window");
        Check(!Window.GetInputState().IsMouseButtonDown(Artnae::Platform::MouseButton::Left) &&
                Window.GetInputState().WasMouseButtonReleased(Artnae::Platform::MouseButton::Left),
            "focus loss clears held input and reports a release edge");

        SDL_VirtualJoystickDesc VirtualDescription;
        SDL_INIT_INTERFACE(&VirtualDescription);
        VirtualDescription.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        VirtualDescription.naxes = SDL_GAMEPAD_AXIS_COUNT;
        VirtualDescription.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        VirtualDescription.axis_mask = (1U << SDL_GAMEPAD_AXIS_COUNT) - 1U;
        VirtualDescription.button_mask = (1U << SDL_GAMEPAD_BUTTON_COUNT) - 1U;
        VirtualDescription.name = "Artnae virtual gamepad";
        const SDL_JoystickID VirtualGamepadId = SDL_AttachVirtualJoystick(&VirtualDescription);
        Check(VirtualGamepadId != 0, "SDL attaches a virtual gamepad for deterministic input tests");
        if (VirtualGamepadId != 0)
        {
            Check(Window.PollEvents(InputEvents), "window stays open while processing gamepad connection");
            Check(Window.GetInputState().FindGamepad(VirtualGamepadId) != nullptr,
                "gamepad connection creates framework input state");

            SDL_Joystick* VirtualJoystick = SDL_GetJoystickFromID(VirtualGamepadId);
            Check(VirtualJoystick != nullptr, "virtual gamepad joystick is opened by the platform layer");
            if (VirtualJoystick != nullptr)
            {
                Check(SDL_SetJoystickVirtualAxis(VirtualJoystick, SDL_GAMEPAD_AXIS_LEFTX, 16384),
                    "virtual gamepad accepts a steering axis value");
                Check(SDL_SetJoystickVirtualButton(VirtualJoystick, SDL_GAMEPAD_BUTTON_SOUTH, true),
                    "virtual gamepad accepts a button press");
                Check(Window.PollEvents(InputEvents), "window stays open while processing gamepad input");
                const auto* Gamepad = Window.GetInputState().FindGamepad(VirtualGamepadId);
                Check(Gamepad != nullptr && Gamepad->GetAxis(Artnae::Platform::GamepadAxis::LeftX) > 0.4F &&
                        Gamepad->GetAxis(Artnae::Platform::GamepadAxis::LeftX) < 0.6F,
                    "gamepad stick values are normalized to the signed unit range");
                Check(Gamepad != nullptr && Gamepad->IsButtonDown(Artnae::Platform::GamepadButton::South) &&
                        Gamepad->WasButtonPressed(Artnae::Platform::GamepadButton::South),
                    "gamepad button events update held state and press edges");

                Check(SDL_SetJoystickVirtualAxis(VirtualJoystick, SDL_GAMEPAD_AXIS_LEFTX, 0),
                    "virtual gamepad accepts a centered steering axis");
                Check(SDL_SetJoystickVirtualButton(VirtualJoystick, SDL_GAMEPAD_BUTTON_SOUTH, false),
                    "virtual gamepad accepts a button release");
                Check(Window.PollEvents(InputEvents), "window stays open while processing gamepad release");
                Gamepad = Window.GetInputState().FindGamepad(VirtualGamepadId);
                Check(Gamepad != nullptr && !Gamepad->IsButtonDown(Artnae::Platform::GamepadButton::South) &&
                        Gamepad->WasButtonReleased(Artnae::Platform::GamepadButton::South),
                    "gamepad button release updates state and release edges");
            }

            Check(SDL_DetachVirtualJoystick(VirtualGamepadId), "virtual gamepad detaches cleanly");
            Check(Window.PollEvents(InputEvents), "window stays open after gamepad disconnection");
            Check(Window.GetInputState().FindGamepad(VirtualGamepadId) == nullptr,
                "gamepad disconnection removes stale input state");
            bool SawDisconnectEvent = false;
            for (const auto& Event : InputEvents.GetEvents())
            {
                SawDisconnectEvent |= Event.Type == Artnae::Platform::EventType::GamepadDisconnected &&
                    Event.Gamepad == VirtualGamepadId;
            }
            Check(SawDisconnectEvent, "gamepad removal is available to application event handlers");
        }

        auto MovedWindow = std::move(Window);
        Check(MovedWindow.IsOpen() && !Window.IsOpen(), "window transfers native ownership when moved");
        Window = std::move(MovedWindow);
        Check(Window.IsOpen() && !MovedWindow.IsOpen(), "window accepts moved native ownership");

        TestApplication Application;
        Application.WindowToClose = &Window;
        Application.FramesToRun = 3;

        TestApplication InvalidSettingsApplication;
        Artnae::Core::ApplicationRunSettings InvalidSettings;
        InvalidSettings.TargetFrameRate = std::numeric_limits<double>::quiet_NaN();
        const auto InvalidSettingsResult =
            Artnae::Core::ApplicationRunner{}.Run(InvalidSettingsApplication, Window, InvalidSettings);
        Check(InvalidSettingsResult.Status == Artnae::Core::ApplicationRunStatus::InvalidSettings,
            "runner rejects non-finite frame pacing settings");
        Check(InvalidSettingsApplication.InitializeCount == 0,
            "invalid loop settings are rejected before application initialization");

        InvalidSettings.TargetFrameRate = std::numeric_limits<double>::min();
        const auto UnrepresentablePeriodResult =
            Artnae::Core::ApplicationRunner{}.Run(InvalidSettingsApplication, Window, InvalidSettings);
        Check(UnrepresentablePeriodResult.Status == Artnae::Core::ApplicationRunStatus::InvalidSettings,
            "runner rejects a frame rate whose period overflows the system clock");

        const auto Result = Artnae::Core::ApplicationRunner{}.Run(Application, Window);
        Check(Result.Status == Artnae::Core::ApplicationRunStatus::Completed,
            "runner reports normal window closure");
        Check(Result.FrameCount == 3 && Application.UpdateCount == 3,
            "runner updates once per open-window frame");
        Check(Application.InitializeCount == 1 && Application.ShutdownCount == 1,
            "runner pairs successful initialization with shutdown");

        Check(Window.Create(Description, ErrorMessage), "window can be recreated after close");
        TestApplication FailedApplication;
        FailedApplication.InitializeResult = false;
        const auto FailedResult = Artnae::Core::ApplicationRunner{}.Run(FailedApplication, Window);
        Check(FailedResult.Status == Artnae::Core::ApplicationRunStatus::InitializationFailed,
            "runner reports initialization failure");
        Check(FailedApplication.UpdateCount == 0 && FailedApplication.ShutdownCount == 0,
            "runner does not update or shut down an application that failed to initialize");
        Window.Close();

        TestApplication ClosedWindowApplication;
        const auto ClosedWindowResult = Artnae::Core::ApplicationRunner{}.Run(ClosedWindowApplication, Window);
        Check(ClosedWindowResult.Status == Artnae::Core::ApplicationRunStatus::WindowUnavailable,
            "runner rejects a closed window before application initialization");
        Check(ClosedWindowApplication.InitializeCount == 0,
            "runner does not initialize an application without an open window");

        Check(Window.Create({}, ErrorMessage), "window opens for runner exception-safety test");
        TestApplication ThrowingApplication;
        ThrowingApplication.ThrowOnUpdate = true;
        try
        {
            (void)Artnae::Core::ApplicationRunner{}.Run(ThrowingApplication, Window);
            Check(false, "application update exception propagates out of the runner");
        }
        catch (const std::runtime_error&)
        {
            Check(ThrowingApplication.ShutdownCount == 1,
                "runner calls application shutdown when update throws");
        }
        Window.Close();
    }

    void TestInvalidWindowDescription()
    {
        Artnae::Platform::Window Window;
        Artnae::Platform::WindowDescription Description;
        Description.Width = 0;
        std::string ErrorMessage;
        Check(!Window.Create(Description, ErrorMessage), "window rejects non-positive dimensions");
        Check(!ErrorMessage.empty(), "window creation failure explains the invalid description");
        Check(!Window.IsOpen(), "window remains closed after invalid creation request");
    }

    void TestMultipleWindowLifetimes()
    {
        Artnae::Platform::Window FirstWindow;
        Artnae::Platform::Window SecondWindow;
        Artnae::Platform::WindowDescription Description;
        std::string ErrorMessage;
        Check(FirstWindow.Create(Description, ErrorMessage), "first SDL window opens");
        Check(SecondWindow.Create(Description, ErrorMessage), "second SDL window shares the SDL runtime");

        Artnae::Platform::EventQueue Events;
        Check(FirstWindow.PollEvents(Events), "first SDL window remains open after event polling");
        Check(SecondWindow.PollEvents(Events), "second SDL window remains open after event polling");
        FirstWindow.Close();
        Check(SecondWindow.PollEvents(Events), "closing one window keeps the other window operational");
        SecondWindow.Close();
    }
}

int main()
{
    using namespace Artnae::Math;
    const Vector3 Position = TransformPoint(
        CreateTransform({1.0F, 2.0F, 3.0F}, Quaternion{}, {2.0F, 2.0F, 2.0F}), {1.0F, 0.0F, 0.0F});
    Check(std::abs(Position.X - 3.0F) < 0.0001F && std::abs(Position.Y - 2.0F) < 0.0001F &&
        std::abs(Position.Z - 3.0F) < 0.0001F, "TRS transforms points with scale and translation");
    const Vector3 CrossResult = Cross({1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F});
    Check(CrossResult.Z == 1.0F, "cross product follows right-handed convention");
    Check(Length(Normalize(Vector3{3.0F, 0.0F, 4.0F})) > 0.999F, "vector normalization returns unit length");
    Check(Length(Normalize(Vector3{})) == 0.0F, "zero vector normalization is stable");
    const Vector3 ViewOrigin = TransformPoint(CreateLookAt({0.0F, 0.0F, 3.0F}, {}, {0.0F, 1.0F, 0.0F}), {});
    Check(std::abs(ViewOrigin.Z + 3.0F) < 0.0001F, "right-handed look-at places eye at view origin");
    bool InvalidProjectionRejected = false;
    try
    {
        (void)CreatePerspective(1.0F, 0.0F, 0.1F, 100.0F);
    }
    catch (const std::invalid_argument&)
    {
        InvalidProjectionRejected = true;
    }
    Check(InvalidProjectionRejected, "invalid perspective parameters are rejected");

    TestFrameTimer();
    TestFixedStepScheduler();
    TestFixedStepValidation();
    TestPhysicsWorld();
    TestVehicleDynamics();
    TestReflectionRegistry();
    TestSceneHierarchy();
    TestResourceManager();
    TestPerspectiveCamera();
    TestActionMap();
    TestTransformClip();
    TestAudioClip();
    TestUILayout();
    TestInvalidWindowDescription();
    TestMultipleWindowLifetimes();
    TestApplicationRunner();

    if (Failures != 0)
    {
        std::cerr << Failures << " test assertion(s) failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "All Artnae tests passed.\n";
    return EXIT_SUCCESS;
}
