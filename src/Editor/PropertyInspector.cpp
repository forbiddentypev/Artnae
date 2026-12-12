#include <Artnae/Editor/PropertyInspector.hpp>

#include <algorithm>

namespace Artnae::Editor
{
    PropertyInspector::PropertyInspector(Script::TypeRegistry& Registry) noexcept
        : Registry(Registry)
    {
    }

    bool PropertyInspector::Inspect(Script::ObjectHandle NewObject, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        Rows.clear();
        Object = {};
        if (!NewObject.IsValid())
        {
            ErrorMessage = "Cannot inspect an invalid reflected object.";
            return false;
        }
        Script::TypeDescriptor Type;
        if (!Registry.FindType(NewObject.GetTypeId(), Type))
        {
            ErrorMessage = "Reflected object type could not be found.";
            return false;
        }
        Object = std::move(NewObject);
        Rows.reserve(Type.Properties.size());
        for (const auto& Property : Type.Properties)
        {
            PropertyRow Row;
            Row.Descriptor = Property;
            if (!Registry.ReadProperty(Object, Property.Name, Row.Value, ErrorMessage))
            {
                Rows.clear();
                Object = {};
                return false;
            }
            Rows.push_back(std::move(Row));
        }
        return true;
    }

    bool PropertyInspector::SetValue(std::string_view PropertyName, const std::any& Value,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!Object.IsValid())
        {
            ErrorMessage = "Inspector has no selected object.";
            return false;
        }
        if (!Registry.WriteProperty(Object, PropertyName, Value, ErrorMessage))
        {
            return false;
        }
        const auto Row = std::find_if(Rows.begin(), Rows.end(), [PropertyName](const PropertyRow& Candidate)
        {
            return Candidate.Descriptor.Name == PropertyName;
        });
        if (Row != Rows.end())
        {
            Row->Value = Value;
        }
        return true;
    }

    const std::vector<PropertyRow>& PropertyInspector::GetRows() const noexcept
    {
        return Rows;
    }

    void PropertyInspector::Clear() noexcept
    {
        Object = {};
        Rows.clear();
    }
}
