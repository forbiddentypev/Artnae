#include <Artnae/Resources/ResourceManager.hpp>

#include <fstream>
#include <limits>
#include <charconv>
#include <string_view>

namespace Artnae::Resources
{
    namespace
    {
        constexpr std::size_t MaximumImagePixels = 64U * 1024U * 1024U;

        bool IsWithinRoot(const std::filesystem::path& Root, const std::filesystem::path& File)
        {
            auto RootPart = Root.begin();
            auto FilePart = File.begin();
            for (; RootPart != Root.end(); ++RootPart, ++FilePart)
            {
                if (FilePart == File.end() || *RootPart != *FilePart)
                {
                    return false;
                }
            }
            return true;
        }

        bool ReadToken(const std::vector<std::byte>& Data, std::size_t& Cursor, std::string_view& Token)
        {
            while (Cursor < Data.size())
            {
                const unsigned char Value = std::to_integer<unsigned char>(Data[Cursor]);
                if (Value == '#')
                {
                    while (Cursor < Data.size() && std::to_integer<unsigned char>(Data[Cursor]) != '\n') ++Cursor;
                }
                else if (Value == ' ' || Value == '\t' || Value == '\r' || Value == '\n' || Value == '\f')
                {
                    ++Cursor;
                }
                else
                {
                    break;
                }
            }
            const std::size_t Begin = Cursor;
            while (Cursor < Data.size())
            {
                const unsigned char Value = std::to_integer<unsigned char>(Data[Cursor]);
                if (Value == ' ' || Value == '\t' || Value == '\r' || Value == '\n' || Value == '\f' || Value == '#')
                    break;
                ++Cursor;
            }
            if (Cursor == Begin) return false;
            Token = std::string_view(reinterpret_cast<const char*>(Data.data() + Begin), Cursor - Begin);
            return true;
        }

        bool ParsePositiveInt(std::string_view Token, int& Value)
        {
            const auto [End, Error] = std::from_chars(Token.data(), Token.data() + Token.size(), Value);
            return Error == std::errc{} && End == Token.data() + Token.size() && Value > 0;
        }

        std::uint32_t ReadU32(const std::vector<std::byte>& Data, std::size_t Offset)
        {
            return std::to_integer<std::uint32_t>(Data[Offset]) |
                (std::to_integer<std::uint32_t>(Data[Offset + 1]) << 8U) |
                (std::to_integer<std::uint32_t>(Data[Offset + 2]) << 16U) |
                (std::to_integer<std::uint32_t>(Data[Offset + 3]) << 24U);
        }

        std::uint16_t ReadU16(const std::vector<std::byte>& Data, std::size_t Offset)
        {
            return static_cast<std::uint16_t>(std::to_integer<std::uint16_t>(Data[Offset]) |
                (std::to_integer<std::uint16_t>(Data[Offset + 1]) << 8U));
        }

        ImageResourceHandle DecodePpm(const BinaryResource& Binary, std::string& ErrorMessage)
        {
            std::size_t Cursor = 0;
            std::string_view Magic, WidthToken, HeightToken, MaximumToken;
            if (!ReadToken(Binary.Data, Cursor, Magic) || Magic != "P6" ||
                !ReadToken(Binary.Data, Cursor, WidthToken) || !ReadToken(Binary.Data, Cursor, HeightToken) ||
                !ReadToken(Binary.Data, Cursor, MaximumToken))
            {
                ErrorMessage = "PPM image header is malformed or unsupported.";
                return {};
            }
            int Width = 0, Height = 0, Maximum = 0;
            if (!ParsePositiveInt(WidthToken, Width) || !ParsePositiveInt(HeightToken, Height) ||
                !ParsePositiveInt(MaximumToken, Maximum) || Maximum != 255 || Cursor >= Binary.Data.size())
            {
                ErrorMessage = "PPM images require positive dimensions and an 8-bit channel maximum.";
                return {};
            }
            const unsigned char Separator = std::to_integer<unsigned char>(Binary.Data[Cursor++]);
            if (Separator == '\r' && Cursor < Binary.Data.size() &&
                std::to_integer<unsigned char>(Binary.Data[Cursor]) == '\n') ++Cursor;
            else if (!(Separator == ' ' || Separator == '\t' || Separator == '\r' || Separator == '\n'))
            {
                ErrorMessage = "PPM image header is missing the pixel-data separator.";
                return {};
            }
            const std::size_t W = static_cast<std::size_t>(Width);
            const std::size_t H = static_cast<std::size_t>(Height);
            if (W > MaximumImagePixels / H || W * H > (Binary.Data.size() - Cursor) / 3)
            {
                ErrorMessage = "PPM image dimensions exceed limits or pixel data is truncated.";
                return {};
            }
            auto Image = std::make_shared<ImageResource>();
            Image->Path = Binary.Path;
            Image->Width = Width;
            Image->Height = Height;
            Image->Rgba8Pixels.resize(W * H * 4);
            for (std::size_t Y = 0; Y < H; ++Y)
            {
                const std::size_t DestY = H - 1 - Y;
                for (std::size_t X = 0; X < W; ++X)
                {
                    const std::size_t Source = Cursor + (Y * W + X) * 3;
                    const std::size_t Dest = (DestY * W + X) * 4;
                    Image->Rgba8Pixels[Dest] = Binary.Data[Source];
                    Image->Rgba8Pixels[Dest + 1] = Binary.Data[Source + 1];
                    Image->Rgba8Pixels[Dest + 2] = Binary.Data[Source + 2];
                    Image->Rgba8Pixels[Dest + 3] = std::byte{255};
                }
            }
            return Image;
        }

        ImageResourceHandle DecodeBmp(const BinaryResource& Binary, std::string& ErrorMessage)
        {
            const auto& Data = Binary.Data;
            if (Data.size() < 54 || std::to_integer<unsigned char>(Data[0]) != 'B' ||
                std::to_integer<unsigned char>(Data[1]) != 'M')
            {
                ErrorMessage = "Image format is unsupported; expected binary PPM or BMP.";
                return {};
            }
            const std::uint32_t PixelOffset = ReadU32(Data, 10);
            const std::uint32_t HeaderSize = ReadU32(Data, 14);
            const std::int32_t Width = static_cast<std::int32_t>(ReadU32(Data, 18));
            const std::int32_t SignedHeight = static_cast<std::int32_t>(ReadU32(Data, 22));
            const std::uint16_t Planes = ReadU16(Data, 26);
            const std::uint16_t BitsPerPixel = ReadU16(Data, 28);
            const std::uint32_t Compression = ReadU32(Data, 30);
            if (HeaderSize < 40 || HeaderSize > Data.size() - 14 ||
                static_cast<std::size_t>(PixelOffset) < 14 + static_cast<std::size_t>(HeaderSize) ||
                Width <= 0 || SignedHeight == 0 || SignedHeight == INT32_MIN ||
                Planes != 1 || (BitsPerPixel != 24 && BitsPerPixel != 32) || Compression != 0)
            {
                ErrorMessage = "BMP must be uncompressed, positive-width, and 24-bit or 32-bit.";
                return {};
            }
            const std::int32_t Height = SignedHeight < 0 ? -SignedHeight : SignedHeight;
            const std::size_t W = static_cast<std::size_t>(Width);
            const std::size_t H = static_cast<std::size_t>(Height);
            const std::size_t BytesPerPixel = BitsPerPixel / 8;
            if (W > MaximumImagePixels / H || W > (std::numeric_limits<std::size_t>::max() - 3) /
                    BytesPerPixel)
            {
                ErrorMessage = "BMP image dimensions exceed supported limits.";
                return {};
            }
            const std::size_t RowBytes = ((W * BytesPerPixel + 3) / 4) * 4;
            if (H > (Data.size() - std::min<std::size_t>(PixelOffset, Data.size())) / RowBytes ||
                PixelOffset > Data.size())
            {
                ErrorMessage = "BMP pixel data is truncated.";
                return {};
            }
            auto Image = std::make_shared<ImageResource>();
            Image->Path = Binary.Path;
            Image->Width = Width;
            Image->Height = Height;
            Image->Rgba8Pixels.resize(W * H * 4);
            for (std::size_t Y = 0; Y < H; ++Y)
            {
                const std::size_t SourceY = Y;
                const std::size_t DestY = SignedHeight < 0 ? H - 1 - Y : Y;
                for (std::size_t X = 0; X < W; ++X)
                {
                    const std::size_t Source = static_cast<std::size_t>(PixelOffset) + SourceY * RowBytes + X * BytesPerPixel;
                    const std::size_t Dest = (DestY * W + X) * 4;
                    Image->Rgba8Pixels[Dest] = Data[Source + 2];
                    Image->Rgba8Pixels[Dest + 1] = Data[Source + 1];
                    Image->Rgba8Pixels[Dest + 2] = Data[Source];
                    Image->Rgba8Pixels[Dest + 3] = std::byte{255};
                }
            }
            return Image;
        }
    }

    bool ResourceManager::SetRoot(std::filesystem::path NewRoot, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        std::error_code Error;
        auto CanonicalRoot = std::filesystem::weakly_canonical(NewRoot, Error);
        if (Error || !std::filesystem::is_directory(CanonicalRoot, Error) || Error)
        {
            ErrorMessage = "Resource root must be an existing directory.";
            return false;
        }
        std::lock_guard Lock(Mutex);
        Root = std::move(CanonicalRoot);
        Cache.clear();
        ImageCache.clear();
        return true;
    }

    std::filesystem::path ResourceManager::GetRoot() const
    {
        std::lock_guard Lock(Mutex);
        return Root;
    }

    BinaryResourceHandle ResourceManager::LoadBinary(std::filesystem::path RelativePath,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (RelativePath.empty() || RelativePath.is_absolute())
        {
            ErrorMessage = "Resource paths must be non-empty and relative to the configured root.";
            return {};
        }

        std::filesystem::path ActiveRoot;
        {
            std::lock_guard Lock(Mutex);
            ActiveRoot = Root;
        }
        if (ActiveRoot.empty())
        {
            ErrorMessage = "Resource root has not been configured.";
            return {};
        }

        std::error_code Error;
        const auto FullPath = std::filesystem::weakly_canonical(ActiveRoot / RelativePath, Error);
        if (Error || !IsWithinRoot(ActiveRoot, FullPath))
        {
            ErrorMessage = "Resource path resolves outside the configured root.";
            return {};
        }
        const std::string Key = FullPath.generic_string();
        {
            std::lock_guard Lock(Mutex);
            if (const auto Existing = Cache.find(Key); Existing != Cache.end())
            {
                if (auto Resource = Existing->second.lock())
                {
                    return Resource;
                }
            }
        }

        std::ifstream Input(FullPath, std::ios::binary | std::ios::ate);
        if (!Input)
        {
            ErrorMessage = "Could not open resource file: " + RelativePath.generic_string();
            return {};
        }
        const auto End = Input.tellg();
        if (End < 0 || static_cast<std::uintmax_t>(End) > std::numeric_limits<std::size_t>::max() ||
            static_cast<std::uintmax_t>(End) >
                static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max()))
        {
            ErrorMessage = "Resource file size is invalid or exceeds addressable memory.";
            return {};
        }
        auto Resource = std::make_shared<BinaryResource>();
        Resource->Path = FullPath;
        Resource->Data.resize(static_cast<std::size_t>(End));
        Input.seekg(0, std::ios::beg);
        if (!Resource->Data.empty() && !Input.read(reinterpret_cast<char*>(Resource->Data.data()),
                static_cast<std::streamsize>(Resource->Data.size())))
        {
            ErrorMessage = "Could not read complete resource file: " + RelativePath.generic_string();
            return {};
        }

        std::lock_guard Lock(Mutex);
        if (Root != ActiveRoot)
        {
            ErrorMessage = "Resource root changed while the file was loading.";
            return {};
        }
        if (const auto Existing = Cache.find(Key); Existing != Cache.end())
        {
            if (auto Cached = Existing->second.lock())
            {
                return Cached;
            }
            Existing->second = Resource;
        }
        else
        {
            Cache.emplace(Key, Resource);
        }
        return Resource;
    }

    ImageResourceHandle ResourceManager::LoadImage(std::filesystem::path RelativePath,
        std::string& ErrorMessage)
    {
        auto Binary = LoadBinary(std::move(RelativePath), ErrorMessage);
        if (!Binary) return {};
        const std::string Key = Binary->Path.generic_string();
        {
            std::lock_guard Lock(Mutex);
            if (const auto Existing = ImageCache.find(Key); Existing != ImageCache.end())
            {
                if (auto Image = Existing->second.lock()) return Image;
            }
        }
        ImageResourceHandle Image;
        if (Binary->Data.size() >= 2 && std::to_integer<unsigned char>(Binary->Data[0]) == 'P' &&
            std::to_integer<unsigned char>(Binary->Data[1]) == '6')
        {
            Image = DecodePpm(*Binary, ErrorMessage);
        }
        else
        {
            Image = DecodeBmp(*Binary, ErrorMessage);
        }
        if (!Image) return {};
        std::lock_guard Lock(Mutex);
        if (Root.empty() || !IsWithinRoot(Root, Image->Path))
        {
            ErrorMessage = "Resource root changed while the image was decoding.";
            return {};
        }
        auto& Cached = ImageCache[Key];
        if (auto Existing = Cached.lock()) return Existing;
        Cached = Image;
        return Image;
    }

    void ResourceManager::ClearExpired()
    {
        std::lock_guard Lock(Mutex);
        for (auto Entry = Cache.begin(); Entry != Cache.end();)
        {
            if (Entry->second.expired())
            {
                Entry = Cache.erase(Entry);
            }
            else
            {
                ++Entry;
            }
        }
        for (auto Entry = ImageCache.begin(); Entry != ImageCache.end();)
        {
            if (Entry->second.expired()) Entry = ImageCache.erase(Entry);
            else ++Entry;
        }
    }
}
