#pragma once

#include <Artnae/Resources/ResourceManager.hpp>

namespace Artnae::Resources
{
    [[nodiscard]] ImageResourceHandle DecodeStbImage(const BinaryResource& Binary,
        std::string& ErrorMessage);
}
