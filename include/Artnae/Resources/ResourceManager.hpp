#pragma once

#include <Artnae/Math/Vector3.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <array>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Artnae::Resources
{
    struct BinaryResource
    {
        std::filesystem::path Path;
        std::vector<std::byte> Data;
    };

    using BinaryResourceHandle = std::shared_ptr<const BinaryResource>;

    struct ImageResource
    {
        std::filesystem::path Path;
        int Width = 0;
        int Height = 0;
        // RGBA8 rows are stored bottom-to-top for direct OpenGL texture upload.
        std::vector<std::byte> Rgba8Pixels;
    };

    using ImageResourceHandle = std::shared_ptr<const ImageResource>;

    struct ModelVertex
    {
        Math::Vector3 Position{};
        std::array<float, 2> TextureCoordinates{};
    };

    struct ModelResource
    {
        std::filesystem::path Path;
        std::vector<ModelVertex> Vertices;
        std::vector<std::uint32_t> Indices;
    };

    using ModelResourceHandle = std::shared_ptr<const ModelResource>;

    class ResourceManager
    {
    public:
        [[nodiscard]] bool SetRoot(std::filesystem::path Root, std::string& ErrorMessage);
        [[nodiscard]] std::filesystem::path GetRoot() const;
        [[nodiscard]] BinaryResourceHandle LoadBinary(std::filesystem::path RelativePath,
            std::string& ErrorMessage);
        [[nodiscard]] ImageResourceHandle LoadImage(std::filesystem::path RelativePath,
            std::string& ErrorMessage);
        [[nodiscard]] ModelResourceHandle LoadModel(std::filesystem::path RelativePath,
            std::string& ErrorMessage);
        void ClearExpired();

    private:
        mutable std::mutex Mutex;
        std::filesystem::path Root;
        std::unordered_map<std::string, std::weak_ptr<const BinaryResource>> Cache;
        std::unordered_map<std::string, std::weak_ptr<const ImageResource>> ImageCache;
        std::unordered_map<std::string, std::weak_ptr<const ModelResource>> ModelCache;
    };
}
