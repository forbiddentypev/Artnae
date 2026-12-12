#include <Artnae/Scene/Scene.hpp>

#include <Artnae/Math/Functions.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Artnae::Scene
{
    namespace
    {
        bool IsFinite(Math::Vector3 Value) noexcept
        {
            return std::isfinite(Value.X) && std::isfinite(Value.Y) && std::isfinite(Value.Z);
        }

        bool NormalizeTransform(const SceneTransform& Value, SceneTransform& Result,
            std::string& ErrorMessage)
        {
            if (!IsFinite(Value.Position) || !IsFinite(Value.Scale) ||
                !std::isfinite(Value.Rotation.X) || !std::isfinite(Value.Rotation.Y) ||
                !std::isfinite(Value.Rotation.Z) || !std::isfinite(Value.Rotation.W))
            {
                ErrorMessage = "Scene transforms must contain only finite values.";
                return false;
            }
            try
            {
                Result = Value;
                Result.Rotation = Math::Normalize(Value.Rotation);
                return true;
            }
            catch (const std::invalid_argument&)
            {
                ErrorMessage = "Scene transform rotation must be a nonzero quaternion.";
                return false;
            }
        }
    }

    struct Scene::Implementation
    {
        struct ObjectRecord
        {
            SceneObjectDescriptor Descriptor;
            std::vector<SceneObjectId> Children;
        };

        std::unordered_map<SceneObjectId, ObjectRecord> Objects;
        SceneObjectId NextId = 1;
    };

    Scene::Scene()
        : Impl(std::make_unique<Implementation>())
    {
    }
    Scene::~Scene() = default;

    bool Scene::CreateObject(
        const SceneObjectDescription& Description,
        SceneObjectId& Id,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        Id = 0;
        if (Description.Name.empty())
        {
            ErrorMessage = "Scene object names must not be empty.";
            return false;
        }
        SceneTransform Transform;
        if (!NormalizeTransform(Description.Transform, Transform, ErrorMessage))
        {
            return false;
        }
        if (Impl->NextId == 0)
        {
            ErrorMessage = "Scene object identifier capacity has been exhausted.";
            return false;
        }

        const SceneObjectId NewId = Impl->NextId++;
        SceneObjectDescriptor Object{NewId, Description.Name, Transform, 0};
        Impl->Objects.emplace(NewId, Implementation::ObjectRecord{std::move(Object), {}});
        Id = NewId;
        return true;
    }

    bool Scene::DestroyObject(SceneObjectId Id)
    {
        const auto Root = Impl->Objects.find(Id);
        if (Root == Impl->Objects.end())
        {
            return false;
        }
        std::vector<SceneObjectId> Subtree{Id};
        for (std::size_t Index = 0; Index < Subtree.size(); ++Index)
        {
            const auto Object = Impl->Objects.find(Subtree[Index]);
            Subtree.insert(Subtree.end(), Object->second.Children.begin(), Object->second.Children.end());
        }
        if (Root->second.Descriptor.Parent != 0)
        {
            const auto Parent = Impl->Objects.find(Root->second.Descriptor.Parent);
            if (Parent != Impl->Objects.end())
            {
                std::erase(Parent->second.Children, Id);
            }
        }
        for (const SceneObjectId ObjectId : Subtree)
        {
            Impl->Objects.erase(ObjectId);
        }
        return true;
    }

    bool Scene::SetParent(SceneObjectId Id, SceneObjectId ParentId, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        const auto Object = Impl->Objects.find(Id);
        if (Object == Impl->Objects.end())
        {
            ErrorMessage = "Scene object identifier was not found.";
            return false;
        }
        if (Id == ParentId)
        {
            ErrorMessage = "Scene objects cannot be parented to themselves.";
            return false;
        }
        const auto NewParent = Impl->Objects.find(ParentId);
        if (ParentId != 0 && NewParent == Impl->Objects.end())
        {
            ErrorMessage = "Scene parent identifier was not found.";
            return false;
        }
        SceneObjectId Ancestor = ParentId;
        std::size_t TraversedParents = 0;
        while (Ancestor != 0)
        {
            if (Ancestor == Id)
            {
                ErrorMessage = "Scene parenting cannot create a cycle.";
                return false;
            }
            if (++TraversedParents > Impl->Objects.size())
            {
                ErrorMessage = "Scene hierarchy already contains a cycle.";
                return false;
            }
            const auto Parent = Impl->Objects.find(Ancestor);
            if (Parent == Impl->Objects.end())
            {
                ErrorMessage = "Scene hierarchy contains an invalid parent identifier.";
                return false;
            }
            Ancestor = Parent->second.Descriptor.Parent;
        }

        const SceneObjectId PreviousParentId = Object->second.Descriptor.Parent;
        if (PreviousParentId == ParentId)
        {
            return true;
        }
        if (ParentId != 0)
        {
            NewParent->second.Children.push_back(Id);
        }
        if (PreviousParentId != 0)
        {
            const auto PreviousParent = Impl->Objects.find(PreviousParentId);
            if (PreviousParent != Impl->Objects.end())
            {
                std::erase(PreviousParent->second.Children, Id);
            }
        }
        Object->second.Descriptor.Parent = ParentId;
        return true;
    }

    bool Scene::SetTransform(SceneObjectId Id, const SceneTransform& Transform, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        const auto Object = Impl->Objects.find(Id);
        if (Object == Impl->Objects.end())
        {
            ErrorMessage = "Scene object identifier was not found.";
            return false;
        }
        SceneTransform Normalized;
        if (!NormalizeTransform(Transform, Normalized, ErrorMessage))
        {
            return false;
        }
        Object->second.Descriptor.Transform = Normalized;
        return true;
    }

    bool Scene::GetObject(SceneObjectId Id, SceneObjectDescriptor& Object) const
    {
        const auto It = Impl->Objects.find(Id);
        if (It == Impl->Objects.end())
        {
            return false;
        }
        Object = It->second.Descriptor;
        return true;
    }

    std::vector<SceneObjectDescriptor> Scene::GetObjects() const
    {
        std::vector<SceneObjectDescriptor> Result;
        Result.reserve(Impl->Objects.size());
        for (const auto& [Id, Object] : Impl->Objects)
        {
            (void)Id;
            Result.push_back(Object.Descriptor);
        }
        std::sort(Result.begin(), Result.end(),
            [](const SceneObjectDescriptor& Left, const SceneObjectDescriptor& Right)
            {
                return Left.Id < Right.Id;
            });
        return Result;
    }

    bool Scene::GetWorldTransform(SceneObjectId Id, Math::Matrix4& Transform, std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        std::vector<const SceneObjectDescriptor*> Chain;
        SceneObjectId Current = Id;
        while (Current != 0)
        {
            const auto Object = Impl->Objects.find(Current);
            if (Object == Impl->Objects.end())
            {
                ErrorMessage = "Scene object or parent identifier was not found.";
                return false;
            }
            Chain.push_back(&Object->second.Descriptor);
            if (Chain.size() > Impl->Objects.size())
            {
                ErrorMessage = "Scene hierarchy contains a cycle.";
                return false;
            }
            Current = Object->second.Descriptor.Parent;
        }

        Transform = Math::Matrix4{};
        for (auto It = Chain.rbegin(); It != Chain.rend(); ++It)
        {
            const SceneTransform& Local = (*It)->Transform;
            Transform = Math::Multiply(Transform,
                Math::CreateTransform(Local.Position, Local.Rotation, Local.Scale));
        }
        return true;
    }
}
