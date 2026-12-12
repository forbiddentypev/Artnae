#include "StbImageDecoder.hpp"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#include <stb_image.h>

#include <algorithm>
#include <climits>
#include <cstdint>
#include <limits>
#include <memory>

namespace Artnae::Resources
{
    namespace
    {
        constexpr std::size_t MaximumImagePixels = 64U * 1024U * 1024U;
    }

    ImageResourceHandle DecodeStbImage(const BinaryResource& Binary, std::string& ErrorMessage)
    {
        if (Binary.Data.empty() || Binary.Data.size() > static_cast<std::size_t>(INT_MAX))
        {
            ErrorMessage = "Image data is empty or exceeds the decoder's input limit.";
            return {};
        }

        const auto* Input = reinterpret_cast<const stbi_uc*>(Binary.Data.data());
        const int InputSize = static_cast<int>(Binary.Data.size());
        int Width = 0;
        int Height = 0;
        int SourceChannels = 0;
        if (stbi_info_from_memory(Input, InputSize, &Width, &Height, &SourceChannels) == 0 ||
            Width <= 0 || Height <= 0 || SourceChannels <= 0)
        {
            ErrorMessage = "Image format is unsupported or its header is malformed.";
            return {};
        }
        const std::size_t W = static_cast<std::size_t>(Width);
        const std::size_t H = static_cast<std::size_t>(Height);
        if (W > MaximumImagePixels / H || W * H > std::numeric_limits<std::size_t>::max() / 4U)
        {
            ErrorMessage = "Image dimensions exceed the supported pixel limit.";
            return {};
        }

        int DecodedWidth = 0;
        int DecodedHeight = 0;
        int DecodedChannels = 0;
        using ImageData = std::unique_ptr<stbi_uc, decltype(&stbi_image_free)>;
        ImageData Pixels(stbi_load_from_memory(Input, InputSize, &DecodedWidth, &DecodedHeight,
            &DecodedChannels, STBI_rgb_alpha), &stbi_image_free);
        if (!Pixels || DecodedWidth != Width || DecodedHeight != Height)
        {
            ErrorMessage = stbi_failure_reason() != nullptr
                ? std::string("Image decoding failed: ") + stbi_failure_reason()
                : "Image decoding failed.";
            return {};
        }

        auto Image = std::make_shared<ImageResource>();
        Image->Path = Binary.Path;
        Image->Width = Width;
        Image->Height = Height;
        Image->Rgba8Pixels.resize(W * H * 4U);
        const std::size_t RowBytes = W * 4U;
        for (std::size_t Y = 0; Y < H; ++Y)
        {
            const std::size_t SourceY = H - 1U - Y;
            std::copy_n(reinterpret_cast<const std::byte*>(Pixels.get()) + SourceY * RowBytes,
                RowBytes, Image->Rgba8Pixels.data() + Y * RowBytes);
        }
        return Image;
    }
}
