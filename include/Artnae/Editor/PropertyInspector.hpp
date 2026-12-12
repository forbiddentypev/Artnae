#pragma once

#include <Artnae/Script/TypeRegistry.hpp>

#include <any>
#include <string>
#include <vector>

namespace Artnae::Editor
{
    struct PropertyRow
    {
        Script::PropertyDescriptor Descriptor;
        std::any Value;
    };

    class PropertyInspector
    {
    public:
        explicit PropertyInspector(Script::TypeRegistry& Registry) noexcept;
        [[nodiscard]] bool Inspect(Script::ObjectHandle Object, std::string& ErrorMessage);
        [[nodiscard]] bool SetValue(std::string_view PropertyName, const std::any& Value,
            std::string& ErrorMessage);
        [[nodiscard]] const std::vector<PropertyRow>& GetRows() const noexcept;
        void Clear() noexcept;

    private:
        Script::TypeRegistry& Registry;
        Script::ObjectHandle Object;
        std::vector<PropertyRow> Rows;
    };
}
