#pragma once

#include <Artnae/Math/Matrix4.hpp>
#include <Artnae/Math/Quaternion.hpp>
#include <Artnae/Math/Vector3.hpp>

#include <any>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeindex>
#include <tuple>
#include <utility>
#include <vector>

namespace Artnae::Script
{
    using TypeId = std::uint64_t;
    using EnumId = std::uint64_t;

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

    struct AttributeDescriptor
    {
        std::string Name;
        std::string Value;
    };

    struct PropertyDescriptor
    {
        std::string Name;
        ValueKind Kind = ValueKind::Float;
        std::vector<AttributeDescriptor> Attributes;
    };

    struct MethodDescriptor
    {
        std::string Name;
        std::size_t ArgumentCount = 0;
        bool ReturnsValue = false;
    };

    struct TypeDescriptor
    {
        TypeId Id = 0;
        std::string Name;
        std::vector<PropertyDescriptor> Properties;
        std::vector<MethodDescriptor> Methods;
        std::vector<AttributeDescriptor> Attributes;
    };

    struct EnumValueDescriptor
    {
        std::string Name;
        bool IsSigned = true;
        std::int64_t SignedValue = 0;
        std::uint64_t UnsignedValue = 0;
        std::vector<AttributeDescriptor> Attributes;
    };

    struct EnumDescriptor
    {
        EnumId Id = 0;
        std::string Name;
        std::vector<EnumValueDescriptor> Values;
        std::vector<AttributeDescriptor> Attributes;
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
            static_assert(!std::is_void_v<T>, "Reflected types cannot be void.");
            return RegisterTypeImpl(std::move(Name), std::type_index(typeid(T)), ErrorMessage);
        }

        template <typename T>
        [[nodiscard]] EnumId RegisterEnum(std::string Name, std::string& ErrorMessage)
        {
            static_assert(std::is_enum_v<T>, "Registered enum metadata requires an enum type.");
            return RegisterEnumImpl(std::move(Name), std::type_index(typeid(T)), ErrorMessage);
        }

        template <typename T>
        [[nodiscard]] bool RegisterEnumValue(EnumId Id, std::string Name, T Value,
            std::string& ErrorMessage)
        {
            static_assert(std::is_enum_v<T>, "Registered enum values require an enum type.");
            using Underlying = std::underlying_type_t<T>;
            static_assert(sizeof(Underlying) <= sizeof(std::uint64_t), "Enum values wider than 64 bits are unsupported.");
            constexpr bool IsSigned = std::is_signed_v<Underlying>;
            const Underlying RawValue = static_cast<Underlying>(Value);
            const std::int64_t SignedValue = IsSigned ? static_cast<std::int64_t>(RawValue) : 0;
            const std::uint64_t UnsignedValue = IsSigned ? 0 : static_cast<std::uint64_t>(RawValue);
            return RegisterEnumValueImpl(Id, std::move(Name), IsSigned, SignedValue, UnsignedValue,
                std::type_index(typeid(T)), ErrorMessage);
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

        template <typename T, typename Return, typename... Args>
        [[nodiscard]] bool RegisterMethod(TypeId Id, std::string Name, Return (T::*Method)(Args...),
            std::string& ErrorMessage)
        {
            static_assert((std::is_copy_constructible_v<std::remove_cvref_t<Args>> && ...),
                "Reflected method arguments must be copyable values.");
            static_assert(std::is_void_v<Return> || std::is_copy_constructible_v<Return>,
                "Reflected method return values must be copyable.");
            return RegisterMethodImpl(Id, std::move(Name), sizeof...(Args), !std::is_void_v<Return>,
                std::type_index(typeid(T)), MakeMethodInvoker<T, Return, Args...>(Method), ErrorMessage);
        }

        template <typename T, typename Return, typename... Args>
        [[nodiscard]] bool RegisterMethod(TypeId Id, std::string Name,
            Return (T::*Method)(Args...) const, std::string& ErrorMessage)
        {
            static_assert((std::is_copy_constructible_v<std::remove_cvref_t<Args>> && ...),
                "Reflected method arguments must be copyable values.");
            static_assert(std::is_void_v<Return> || std::is_copy_constructible_v<Return>,
                "Reflected method return values must be copyable.");
            return RegisterMethodImpl(Id, std::move(Name), sizeof...(Args), !std::is_void_v<Return>,
                std::type_index(typeid(T)), MakeMethodInvoker<T, Return, Args...>(Method), ErrorMessage);
        }

        [[nodiscard]] bool RegisterTypeAttribute(TypeId Id, std::string Name, std::string Value,
            std::string& ErrorMessage);
        [[nodiscard]] bool RegisterPropertyAttribute(TypeId Id, std::string_view PropertyName,
            std::string Name, std::string Value, std::string& ErrorMessage);
        [[nodiscard]] bool RegisterEnumAttribute(EnumId Id, std::string Name, std::string Value,
            std::string& ErrorMessage);
        [[nodiscard]] bool RegisterEnumValueAttribute(EnumId Id, std::string_view ValueName,
            std::string Name, std::string Value, std::string& ErrorMessage);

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
        [[nodiscard]] bool FindEnum(EnumId Id, EnumDescriptor& Descriptor) const;
        [[nodiscard]] std::vector<EnumDescriptor> GetEnums() const;
        [[nodiscard]] bool ReadProperty(const ObjectHandle& Object, std::string_view Name,
            std::any& Value, std::string& ErrorMessage) const;
        [[nodiscard]] bool WriteProperty(const ObjectHandle& Object, std::string_view Name,
            const std::any& Value, std::string& ErrorMessage) const;
        [[nodiscard]] bool InvokeMethod(const ObjectHandle& Object, std::string_view Name,
            const std::vector<std::any>& Arguments, std::any& Result, std::string& ErrorMessage) const;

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

        template <typename T, typename Return, typename... Args, typename Method>
        [[nodiscard]] static auto MakeMethodInvoker(Method MethodPointer)
        {
            return [MethodPointer](void* Object, const std::vector<std::any>& Arguments,
                       std::any& Result, std::string& ErrorMessage) -> bool
            {
                if (Arguments.size() != sizeof...(Args))
                {
                    ErrorMessage = "Reflected method argument count does not match.";
                    return false;
                }
                const auto TypedArguments = [&]<std::size_t... Index>(std::index_sequence<Index...>)
                {
                    return std::tuple<const std::remove_cvref_t<Args>*...>{
                        std::any_cast<std::remove_cvref_t<Args>>(&Arguments[Index])...};
                }(std::index_sequence_for<Args...>{});
                const bool Valid = std::apply([](auto... Values) { return ((Values != nullptr) && ...); },
                    TypedArguments);
                if (!Valid)
                {
                    ErrorMessage = "Reflected method argument type does not match.";
                    return false;
                }
                try
                {
                    if constexpr (std::is_void_v<Return>)
                    {
                        std::apply([&](auto... Values)
                        {
                            (static_cast<T*>(Object)->*MethodPointer)(*Values...);
                        }, TypedArguments);
                        Result.reset();
                    }
                    else
                    {
                        Result = std::apply([&](auto... Values)
                        {
                            return (static_cast<T*>(Object)->*MethodPointer)(*Values...);
                        }, TypedArguments);
                    }
                    return true;
                }
                catch (const std::exception& Exception)
                {
                    ErrorMessage = Exception.what();
                    return false;
                }
                catch (...)
                {
                    ErrorMessage = "Reflected method threw an unknown exception.";
                    return false;
                }
            };
        }

        [[nodiscard]] TypeId RegisterTypeImpl(std::string Name, std::type_index NativeType,
            std::string& ErrorMessage);
        [[nodiscard]] EnumId RegisterEnumImpl(std::string Name, std::type_index NativeType,
            std::string& ErrorMessage);
        [[nodiscard]] bool RegisterEnumValueImpl(EnumId Id, std::string Name, bool IsSigned,
            std::int64_t SignedValue, std::uint64_t UnsignedValue,
            std::type_index NativeType, std::string& ErrorMessage);
        [[nodiscard]] bool RegisterTypeAttributeImpl(TypeId Id, std::string Name, std::string Value,
            std::string& ErrorMessage);
        [[nodiscard]] bool RegisterPropertyAttributeImpl(TypeId Id, std::string_view PropertyName,
            std::string Name, std::string Value, std::string& ErrorMessage);
        [[nodiscard]] bool RegisterEnumAttributeImpl(EnumId Id, std::string Name, std::string Value,
            std::string& ErrorMessage);
        [[nodiscard]] bool RegisterEnumValueAttributeImpl(EnumId Id, std::string_view ValueName,
            std::string Name, std::string Value, std::string& ErrorMessage);
        [[nodiscard]] bool RegisterPropertyImpl(TypeId Id, std::string Name, ValueKind Kind,
            std::type_index DeclaringType, std::type_index PropertyType,
            std::function<bool(const void*, std::any&, std::string&)> Getter,
            std::function<bool(void*, const std::any&, std::string&)> Setter,
            std::string& ErrorMessage);
        [[nodiscard]] bool RegisterMethodImpl(TypeId Id, std::string Name, std::size_t ArgumentCount,
            bool ReturnsValue, std::type_index DeclaringType,
            std::function<bool(void*, const std::vector<std::any>&, std::any&, std::string&)> Invoker,
            std::string& ErrorMessage);
        [[nodiscard]] ObjectHandle CreateHandleImpl(std::shared_ptr<void> Lifetime, void* Object,
            TypeId Id, std::type_index ActualType, std::string& ErrorMessage) const;
    };

    [[nodiscard]] TypeId GetStableTypeId(std::string_view StableName) noexcept;
}
