#pragma once

#include <Artnae/Resources/ResourceManager.hpp>

namespace Artnae::Resources
{
    [[nodiscard]] ModelResourceHandle ImportAssimpModel(const BinaryResource& Binary,
        std::string& ErrorMessage);
}
