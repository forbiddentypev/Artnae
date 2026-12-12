#include <Artnae/Script/TypeRegistry.hpp>

#include <algorithm>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>

namespace Artnae::Script
{
    namespace
    {
        struct RegisteredProperty
        {
            PropertyDescriptor Descriptor;
            std::type_index PropertyType{typeid(void)};
            std::function<bool(const void*, std::any&, std::string&)> Getter;
            std::function<bool(void*, const std::any&, std::string&)> Setter;
        };

        struct RegisteredMethod
        {
            MethodDescriptor Descriptor;
            std::function<bool(void*, const std::vector<std::any>&, std::any&, std::string&)> Invoker;
        };

        struct RegisteredType
        {
            TypeDescriptor Descriptor;
            std::type_index NativeType{typeid(void)};
            std::vector<RegisteredProperty> Properties;
            std::vector<RegisteredMethod> Methods;
        };

        struct RegisteredEnum
        {
            EnumDescriptor Descriptor;
            std::type_index NativeType{typeid(void)};
        };

        bool AddAttribute(std::vector<AttributeDescriptor>& Attributes, std::string Name,
            std::string Value, std::string& ErrorMessage)
        {
            if (Name.empty())
            {
                ErrorMessage = "Reflected attribute names must not be empty.";
                return false;
            }
            const auto Existing = std::find_if(Attributes.begin(), Attributes.end(),
                [&Name](const AttributeDescriptor& Attribute) { return Attribute.Name == Name; });
            if (Existing != Attributes.end())
            {
                ErrorMessage = "Reflected attribute name is already registered on this member.";
                return false;
            }
            Attributes.push_back({std::move(Name), std::move(Value)});
            return true;
        }
    }

    struct TypeRegistry::Implementation
    {
        mutable std::shared_mutex Mutex;
        std::unordered_map<TypeId, RegisteredType> Types;
        std::unordered_map<EnumId, RegisteredEnum> Enums;
    };

    ObjectHandle::ObjectHandle(
        std::shared_ptr<void> Lifetime,
        void* Object,
        TypeId Id,
        std::type_index ActualType)
        : Lifetime(std::move(Lifetime)), Object(Object), Id(Id), ActualType(ActualType)
    {
    }

    bool ObjectHandle::IsValid() const noexcept
    {
        return Lifetime != nullptr && Object != nullptr && Id != 0;
    }

    TypeId ObjectHandle::GetTypeId() const noexcept
    {
        return IsValid() ? Id : 0;
    }

    TypeRegistry::TypeRegistry()
        : Impl(std::make_unique<Implementation>())
    {
    }

    TypeRegistry::~TypeRegistry() = default;

    TypeId TypeRegistry::RegisterTypeImpl(
        std::string Name,
        std::type_index NativeType,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (Name.empty())
        {
            ErrorMessage = "Reflected type names must not be empty.";
            return 0;
        }
        const TypeId Id = GetStableTypeId(Name);
        std::unique_lock Lock(Impl->Mutex);
        const auto Existing = Impl->Types.find(Id);
        if (Existing != Impl->Types.end())
        {
            ErrorMessage = Existing->second.Descriptor.Name == Name
                ? "Reflected type name is already registered."
                : "Stable reflected type identifier collision detected.";
            return 0;
        }

        RegisteredType Type;
        Type.Descriptor.Id = Id;
        Type.Descriptor.Name = std::move(Name);
        Type.NativeType = NativeType;
        Impl->Types.emplace(Id, std::move(Type));
        return Id;
    }

    bool TypeRegistry::RegisterPropertyImpl(
        TypeId Id,
        std::string Name,
        ValueKind Kind,
        std::type_index DeclaringType,
        std::type_index PropertyType,
        std::function<bool(const void*, std::any&, std::string&)> Getter,
        std::function<bool(void*, const std::any&, std::string&)> Setter,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (Name.empty())
        {
            ErrorMessage = "Reflected property names must not be empty.";
            return false;
        }
        std::unique_lock Lock(Impl->Mutex);
        const auto Type = Impl->Types.find(Id);
        if (Type == Impl->Types.end())
        {
            ErrorMessage = "Reflected type identifier was not found.";
            return false;
        }
        if (Type->second.NativeType != DeclaringType)
        {
            ErrorMessage = "Property declaring type does not match the registered type.";
            return false;
        }
        const auto Duplicate = std::find_if(Type->second.Properties.begin(), Type->second.Properties.end(),
            [&Name](const RegisteredProperty& Property) { return Property.Descriptor.Name == Name; });
        if (Duplicate != Type->second.Properties.end())
        {
            ErrorMessage = "Reflected property name is already registered on this type.";
            return false;
        }

        Type->second.Descriptor.Properties.push_back({Name, Kind, {}});
        Type->second.Properties.push_back({{std::move(Name), Kind, {}}, PropertyType,
            std::move(Getter), std::move(Setter)});
        return true;
    }

    bool TypeRegistry::RegisterMethodImpl(TypeId Id, std::string Name, std::size_t ArgumentCount,
        bool ReturnsValue, std::type_index DeclaringType,
        std::function<bool(void*, const std::vector<std::any>&, std::any&, std::string&)> Invoker,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (Name.empty())
        {
            ErrorMessage = "Reflected method names must not be empty.";
            return false;
        }
        std::unique_lock Lock(Impl->Mutex);
        const auto Type = Impl->Types.find(Id);
        if (Type == Impl->Types.end())
        {
            ErrorMessage = "Reflected type identifier was not found.";
            return false;
        }
        if (Type->second.NativeType != DeclaringType)
        {
            ErrorMessage = "Method declaring type does not match the registered type.";
            return false;
        }
        const auto Duplicate = std::find_if(Type->second.Methods.begin(), Type->second.Methods.end(),
            [&Name](const RegisteredMethod& Method) { return Method.Descriptor.Name == Name; });
        if (Duplicate != Type->second.Methods.end())
        {
            ErrorMessage = "Reflected method name is already registered on this type.";
            return false;
        }
        MethodDescriptor Descriptor{std::move(Name), ArgumentCount, ReturnsValue};
        Type->second.Descriptor.Methods.push_back(Descriptor);
        Type->second.Methods.push_back({std::move(Descriptor), std::move(Invoker)});
        return true;
    }

    EnumId TypeRegistry::RegisterEnumImpl(
        std::string Name,
        std::type_index NativeType,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (Name.empty())
        {
            ErrorMessage = "Reflected enum names must not be empty.";
            return 0;
        }
        const EnumId Id = GetStableTypeId(Name);
        std::unique_lock Lock(Impl->Mutex);
        const auto Existing = Impl->Enums.find(Id);
        if (Existing != Impl->Enums.end())
        {
            ErrorMessage = Existing->second.Descriptor.Name == Name
                ? "Reflected enum name is already registered."
                : "Stable reflected enum identifier collision detected.";
            return 0;
        }
        RegisteredEnum Enum;
        Enum.Descriptor.Id = Id;
        Enum.Descriptor.Name = std::move(Name);
        Enum.NativeType = NativeType;
        Impl->Enums.emplace(Id, std::move(Enum));
        return Id;
    }

    bool TypeRegistry::RegisterEnumValueImpl(
        EnumId Id,
        std::string Name,
        bool IsSigned,
        std::int64_t SignedValue,
        std::uint64_t UnsignedValue,
        std::type_index NativeType,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (Name.empty())
        {
            ErrorMessage = "Reflected enum value names must not be empty.";
            return false;
        }
        std::unique_lock Lock(Impl->Mutex);
        const auto Enum = Impl->Enums.find(Id);
        if (Enum == Impl->Enums.end())
        {
            ErrorMessage = "Reflected enum identifier was not found.";
            return false;
        }
        if (Enum->second.NativeType != NativeType)
        {
            ErrorMessage = "Enum value type does not match the registered enum.";
            return false;
        }
        const auto Duplicate = std::find_if(Enum->second.Descriptor.Values.begin(),
            Enum->second.Descriptor.Values.end(),
            [&Name](const EnumValueDescriptor& Value) { return Value.Name == Name; });
        if (Duplicate != Enum->second.Descriptor.Values.end())
        {
            ErrorMessage = "Reflected enum value name is already registered.";
            return false;
        }
        Enum->second.Descriptor.Values.push_back(
            {std::move(Name), IsSigned, SignedValue, UnsignedValue, {}});
        return true;
    }

    bool TypeRegistry::RegisterTypeAttributeImpl(
        TypeId Id,
        std::string Name,
        std::string Value,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        std::unique_lock Lock(Impl->Mutex);
        const auto Type = Impl->Types.find(Id);
        if (Type == Impl->Types.end())
        {
            ErrorMessage = "Reflected type identifier was not found.";
            return false;
        }
        return AddAttribute(Type->second.Descriptor.Attributes, std::move(Name), std::move(Value), ErrorMessage);
    }

    bool TypeRegistry::RegisterPropertyAttributeImpl(
        TypeId Id,
        std::string_view PropertyName,
        std::string Name,
        std::string Value,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        std::unique_lock Lock(Impl->Mutex);
        const auto Type = Impl->Types.find(Id);
        if (Type == Impl->Types.end())
        {
            ErrorMessage = "Reflected type identifier was not found.";
            return false;
        }
        const auto Property = std::find_if(Type->second.Properties.begin(), Type->second.Properties.end(),
            [PropertyName](const RegisteredProperty& Candidate)
            {
                return Candidate.Descriptor.Name == PropertyName;
            });
        if (Property == Type->second.Properties.end())
        {
            ErrorMessage = "Reflected property name was not found.";
            return false;
        }
        const bool Added = AddAttribute(Property->Descriptor.Attributes, Name, Value, ErrorMessage);
        if (Added)
        {
            const auto PublicProperty = std::find_if(Type->second.Descriptor.Properties.begin(),
                Type->second.Descriptor.Properties.end(),
                [PropertyName](const PropertyDescriptor& Candidate) { return Candidate.Name == PropertyName; });
            PublicProperty->Attributes.push_back({std::move(Name), std::move(Value)});
        }
        return Added;
    }

    bool TypeRegistry::RegisterEnumAttributeImpl(
        EnumId Id,
        std::string Name,
        std::string Value,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        std::unique_lock Lock(Impl->Mutex);
        const auto Enum = Impl->Enums.find(Id);
        if (Enum == Impl->Enums.end())
        {
            ErrorMessage = "Reflected enum identifier was not found.";
            return false;
        }
        return AddAttribute(Enum->second.Descriptor.Attributes, std::move(Name), std::move(Value), ErrorMessage);
    }

    bool TypeRegistry::RegisterEnumValueAttributeImpl(
        EnumId Id,
        std::string_view ValueName,
        std::string Name,
        std::string Value,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        std::unique_lock Lock(Impl->Mutex);
        const auto Enum = Impl->Enums.find(Id);
        if (Enum == Impl->Enums.end())
        {
            ErrorMessage = "Reflected enum identifier was not found.";
            return false;
        }
        const auto Entry = std::find_if(Enum->second.Descriptor.Values.begin(),
            Enum->second.Descriptor.Values.end(),
            [ValueName](const EnumValueDescriptor& Candidate) { return Candidate.Name == ValueName; });
        if (Entry == Enum->second.Descriptor.Values.end())
        {
            ErrorMessage = "Reflected enum value name was not found.";
            return false;
        }
        return AddAttribute(Entry->Attributes, std::move(Name), std::move(Value), ErrorMessage);
    }

    bool TypeRegistry::RegisterTypeAttribute(TypeId Id, std::string Name, std::string Value,
        std::string& ErrorMessage)
    {
        return RegisterTypeAttributeImpl(Id, std::move(Name), std::move(Value), ErrorMessage);
    }

    bool TypeRegistry::RegisterPropertyAttribute(TypeId Id, std::string_view PropertyName,
        std::string Name, std::string Value, std::string& ErrorMessage)
    {
        return RegisterPropertyAttributeImpl(Id, PropertyName, std::move(Name), std::move(Value), ErrorMessage);
    }

    bool TypeRegistry::RegisterEnumAttribute(EnumId Id, std::string Name, std::string Value,
        std::string& ErrorMessage)
    {
        return RegisterEnumAttributeImpl(Id, std::move(Name), std::move(Value), ErrorMessage);
    }

    bool TypeRegistry::RegisterEnumValueAttribute(EnumId Id, std::string_view ValueName,
        std::string Name, std::string Value, std::string& ErrorMessage)
    {
        return RegisterEnumValueAttributeImpl(Id, ValueName, std::move(Name), std::move(Value), ErrorMessage);
    }

    ObjectHandle TypeRegistry::CreateHandleImpl(
        std::shared_ptr<void> Lifetime,
        void* Object,
        TypeId Id,
        std::type_index ActualType,
        std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        if (Object == nullptr || Lifetime == nullptr)
        {
            ErrorMessage = "Cannot create a reflected handle for an empty object.";
            return {};
        }
        std::shared_lock Lock(Impl->Mutex);
        const auto Type = Impl->Types.find(Id);
        if (Type == Impl->Types.end())
        {
            ErrorMessage = "Reflected type identifier was not found.";
            return {};
        }
        if (Type->second.NativeType != ActualType)
        {
            ErrorMessage = "Object type does not match the registered reflected type.";
            return {};
        }
        return ObjectHandle(std::move(Lifetime), Object, Id, ActualType);
    }

    bool TypeRegistry::FindType(TypeId Id, TypeDescriptor& Descriptor) const
    {
        std::shared_lock Lock(Impl->Mutex);
        const auto Type = Impl->Types.find(Id);
        if (Type == Impl->Types.end())
        {
            return false;
        }
        Descriptor = Type->second.Descriptor;
        return true;
    }

    std::vector<TypeDescriptor> TypeRegistry::GetTypes() const
    {
        std::shared_lock Lock(Impl->Mutex);
        std::vector<TypeDescriptor> Result;
        Result.reserve(Impl->Types.size());
        for (const auto& [Id, Type] : Impl->Types)
        {
            (void)Id;
            Result.push_back(Type.Descriptor);
        }
        std::sort(Result.begin(), Result.end(),
            [](const TypeDescriptor& Left, const TypeDescriptor& Right) { return Left.Id < Right.Id; });
        return Result;
    }

    bool TypeRegistry::FindEnum(EnumId Id, EnumDescriptor& Descriptor) const
    {
        std::shared_lock Lock(Impl->Mutex);
        const auto Enum = Impl->Enums.find(Id);
        if (Enum == Impl->Enums.end())
        {
            return false;
        }
        Descriptor = Enum->second.Descriptor;
        return true;
    }

    std::vector<EnumDescriptor> TypeRegistry::GetEnums() const
    {
        std::shared_lock Lock(Impl->Mutex);
        std::vector<EnumDescriptor> Result;
        Result.reserve(Impl->Enums.size());
        for (const auto& [Id, Enum] : Impl->Enums)
        {
            (void)Id;
            Result.push_back(Enum.Descriptor);
        }
        std::sort(Result.begin(), Result.end(),
            [](const EnumDescriptor& Left, const EnumDescriptor& Right) { return Left.Id < Right.Id; });
        return Result;
    }

    bool TypeRegistry::ReadProperty(
        const ObjectHandle& Object,
        std::string_view Name,
        std::any& Value,
        std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        Value.reset();
        if (!Object.IsValid())
        {
            ErrorMessage = "Reflected object handle is empty or invalid.";
            return false;
        }

        std::function<bool(const void*, std::any&, std::string&)> Getter;
        {
            std::shared_lock Lock(Impl->Mutex);
            const auto Type = Impl->Types.find(Object.Id);
            if (Type == Impl->Types.end() || Type->second.NativeType != Object.ActualType)
            {
                ErrorMessage = "Reflected object type is not registered in this registry.";
                return false;
            }
            const auto Property = std::find_if(Type->second.Properties.begin(), Type->second.Properties.end(),
                [Name](const RegisteredProperty& Candidate) { return Candidate.Descriptor.Name == Name; });
            if (Property == Type->second.Properties.end())
            {
                ErrorMessage = "Reflected property name was not found.";
                return false;
            }
            Getter = Property->Getter;
        }
        return Getter(Object.Object, Value, ErrorMessage);
    }

    bool TypeRegistry::WriteProperty(
        const ObjectHandle& Object,
        std::string_view Name,
        const std::any& Value,
        std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        if (!Object.IsValid())
        {
            ErrorMessage = "Reflected object handle is empty or invalid.";
            return false;
        }

        std::function<bool(void*, const std::any&, std::string&)> Setter;
        std::type_index PropertyType{typeid(void)};
        {
            std::shared_lock Lock(Impl->Mutex);
            const auto Type = Impl->Types.find(Object.Id);
            if (Type == Impl->Types.end() || Type->second.NativeType != Object.ActualType)
            {
                ErrorMessage = "Reflected object type is not registered in this registry.";
                return false;
            }
            const auto Property = std::find_if(Type->second.Properties.begin(), Type->second.Properties.end(),
                [Name](const RegisteredProperty& Candidate) { return Candidate.Descriptor.Name == Name; });
            if (Property == Type->second.Properties.end())
            {
                ErrorMessage = "Reflected property name was not found.";
                return false;
            }
            Setter = Property->Setter;
            PropertyType = Property->PropertyType;
        }
        if (!Value.has_value() || std::type_index(Value.type()) != PropertyType)
        {
            ErrorMessage = "Property value has the wrong registered type.";
            return false;
        }
        return Setter(Object.Object, Value, ErrorMessage);
    }

    bool TypeRegistry::InvokeMethod(const ObjectHandle& Object, std::string_view Name,
        const std::vector<std::any>& Arguments, std::any& Result, std::string& ErrorMessage) const
    {
        ErrorMessage.clear();
        Result.reset();
        if (!Object.IsValid())
        {
            ErrorMessage = "Reflected object handle is empty or invalid.";
            return false;
        }
        std::function<bool(void*, const std::vector<std::any>&, std::any&, std::string&)> Invoker;
        {
            std::shared_lock Lock(Impl->Mutex);
            const auto Type = Impl->Types.find(Object.Id);
            if (Type == Impl->Types.end() || Type->second.NativeType != Object.ActualType)
            {
                ErrorMessage = "Reflected object type is not registered in this registry.";
                return false;
            }
            const auto Method = std::find_if(Type->second.Methods.begin(), Type->second.Methods.end(),
                [Name](const RegisteredMethod& Candidate) { return Candidate.Descriptor.Name == Name; });
            if (Method == Type->second.Methods.end())
            {
                ErrorMessage = "Reflected method name was not found.";
                return false;
            }
            Invoker = Method->Invoker;
        }
        return Invoker(Object.Object, Arguments, Result, ErrorMessage);
    }

    TypeId GetStableTypeId(std::string_view StableName) noexcept
    {
        constexpr TypeId Offset = 14695981039346656037ULL;
        constexpr TypeId Prime = 1099511628211ULL;
        TypeId Hash = Offset;
        for (const char Character : StableName)
        {
            Hash ^= static_cast<unsigned char>(Character);
            Hash *= Prime;
        }
        return Hash == 0 ? 1 : Hash;
    }
}
