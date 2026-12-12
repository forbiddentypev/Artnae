#include <Artnae/Resources/ResourceManager.hpp>

#include <fstream>
#include <limits>

namespace Artnae::Resources
{
    namespace
    {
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
    }
}
