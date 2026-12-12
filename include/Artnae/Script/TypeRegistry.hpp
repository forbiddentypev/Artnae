#pragma once

#include <Artnae/Math/Matrix4.hpp>
#include <Artnae/Math/Quaternion.hpp>
#include <Artnae/Math/Vector3.hpp>

#include <any>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeindex>
#include <utility>
#include <vector>

namespace Artnae::Script
{
    using TypeId = std::uint64_t;

    enum class ValueKind
    {
        Boolean,
        SignedInteger,
        UnsignedInteger,
        Float,
        Double,
        String,
        Vector3,
        Quaternion,
        Matrix4
    };

    struct PropertyDescriptor
    {
        std::string Name;
        ValueKind Kind = ValueKind::Float;
    };

    struct TypeDescriptor
    {
        TypeId Id = 0;
        std::string Name;
        std::vector<PropertyDescriptor> Properties;
    };

    class ObjectHandle
    {
    public:
        ObjectHandle() = default;
        [[nodiscard]] bool IsValid() const noexcept;
        [[nodiscard]] TypeId GetTypeId() const noexcept;

    private:
        friend class TypeRegistry;
        ObjectHandle(std::shared_ptr<void> Lifetime, void* Object, TypeId Id, std::type_index ActualType);

        std::shared_ptr<void> Lifetime;
        void* Object = nullptr;
        TypeId Id = 0;
        std::type_index ActualType{typeid(void)};
    };

    class TypeRegistry
    {
    public:
        TypeRegistry();
        ~TypeRegistry();

        TypeRegistry(const TypeRegistry&) = delete;
        TypeRegistry& operator=(const TypeRegistry&) = delete;

        template <typename T>
        [[nodiscard]] TypeId RegisterType(std::string Name, std::string& ErrorMessage)
        {
            return RegisterTypeImpl(std::move(Name), std::type_index(typeid(T)), ErrorMessage);
        }

        template <typename T, typename Member>
        [[nodiscard]] bool RegisterProperty(TypeId Id, std::string Name, Member T::* MemberPointer,
            std::string& ErrorMessage)
        {
            static_assert(!std::is_const_v<Member>, "Reflected properties must be mutable data members.");
            static_assert(std::is_copy_constructible_v<Member> && std::is_copy_assignable_v<Member>,
                "Reflected properties must be copyable values.");
            constexpr ValueKind Kind = GetValueKind<Member>();
            const auto Getter = [MemberPointer](const void* Object, std::any& Value, std::string&) -> bool
            {
                Value = static_cast<const T*>(Object)->*MemberPointer;
                return true;
            };
            const auto Setter = [MemberPointer](void* Object, const std::any& Value,
                std::string& Error) -> bool
            {
                const auto* TypedValue = std::any_cast<Member>(&Value);
                if (TypedValue == nullptr)
                {
                    Error = "Property value has the wrong registered type.";
                    return false;
                }
                static_cast<T*>(Object)->*MemberPointer = *TypedValue;
                return true;
            };
            return RegisterPropertyImpl(Id, std::move(Name), Kind, std::type_index(typeid(T)),
                std::type_index(typeid(Member)), Getter, Setter, ErrorMessage);
        }

        template <typename T>
        [[nodiscard]] ObjectHandle CreateHandle(const std::shared_ptr<T>& Object, TypeId Id,
            std::string& ErrorMessage) const
        {
            static_assert(!std::is_const_v<T>, "Reflected objects must be mutable instances.");
            if (!Object)
            {
                ErrorMessage = "Cannot create a reflected handle for a null object.";
                return {};
            }
            std::shared_ptr<void> Lifetime(Object, static_cast<void*>(Object.get()));
            return CreateHandleImpl(std::move(Lifetime), Object.get(), Id,
                std::type_index(typeid(T)), ErrorMessage);
        }

        [[nodiscard]] bool FindType(TypeId Id, TypeDescriptor& Descriptor) const;
        [[nodiscard]] std::vector<TypeDescriptor> GetTypes() const;
        [[nodiscard]] bool ReadProperty(const ObjectHandle& Object, std::string_view Name,
            std::any& Value, std::string& ErrorMessage) const;
        [[nodiscard]] bool WriteProperty(const ObjectHandle& Object, std::string_view Name,
            const std::any& Value, std::string& ErrorMessage) const;

    private:
        struct Implementation;
        std::unique_ptr<Implementation> Impl;

        template <typename T>
        [[nodiscard]] static constexpr ValueKind GetValueKind()
        {
            using Value = std::remove_cv_t<T>;
            if constexpr (std::is_same_v<Value, bool>) return ValueKind::Boolean;
            else if constexpr (std::is_integral_v<Value> && std::is_signed_v<Value>)
                return ValueKind::SignedInteger;
            else if constexpr (std::is_integral_v<Value> && std::is_unsigned_v<Value>)
                return ValueKind::UnsignedInteger;
            else if constexpr (std::is_same_v<Value, float>) return ValueKind::Float;
            else if constexpr (std::is_same_v<Value, double>) return ValueKind::Double;
            else if constexpr (std::is_same_v<Value, std::string>) return ValueKind::String;
            else if constexpr (std::is_same_v<Value, Math::Vector3>) return ValueKind::Vector3;
            else if constexpr (std::is_same_v<Value, Math::Quaternion>) return ValueKind::Quaternion;
            else if constexpr (std::is_same_v<Value, Math::Matrix4>) return ValueKind::Matrix4;
            else
            {
                static_assert(!std::is_same_v<Value, Value>, "Unsupported reflected property type.");
            }
        }

        [[nodiscard]] TypeId RegisterTypeImpl(std::string Name, std::type_index NativeType,
            std::string& ErrorMessage);
        [[nodiscard]] bool RegisterPropertyImpl(TypeId Id, std::string Name, ValueKind Kind,
            std::type_index DeclaringType, std::type_index PropertyType,
            std::function<bool(const void*, std::any&, std::string&)> Getter,
            std::function<bool(void*, const std::any&, std::string&)> Setter,
            std::string& ErrorMessage);
        [[nodiscard]] ObjectHandle CreateHandleImpl(std::shared_ptr<void> Lifetime, void* Object,
            TypeId Id, std::type_index ActualType, std::string& ErrorMessage) const;
    };

    [[nodiscard]] TypeId GetStableTypeId(std::string_view StableName) noexcept;
}
