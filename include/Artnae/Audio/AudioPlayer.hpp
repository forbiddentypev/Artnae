#pragma once

#include <memory>
#include <cstddef>
#include <span>
#include <mutex>
#include <string>
#include <vector>

struct SDL_AudioStream;

namespace Artnae::Audio
{
    struct AudioClip
    {
        // Interleaved stereo float PCM at 48 kHz.
        std::vector<float> Samples;
        [[nodiscard]] static std::shared_ptr<const AudioClip> Create(std::vector<float> Samples,
            std::string& ErrorMessage);
        [[nodiscard]] static std::shared_ptr<const AudioClip> DecodeWav(
            std::span<const std::byte> Data, std::string& ErrorMessage);
    };

    class AudioPlayer
    {
    public:
        AudioPlayer() = default;
        ~AudioPlayer();
        AudioPlayer(const AudioPlayer&) = delete;
        AudioPlayer& operator=(const AudioPlayer&) = delete;

        [[nodiscard]] bool Initialize(std::string& ErrorMessage);
        void Shutdown() noexcept;
        [[nodiscard]] bool IsInitialized() const noexcept;
        [[nodiscard]] bool Play(std::shared_ptr<const AudioClip> Clip, bool Loop,
            std::string& ErrorMessage);
        void Stop() noexcept;

    private:
        static void AudioCallback(void* UserData, ::SDL_AudioStream* Stream,
            int AdditionalAmount, int TotalAmount);
        mutable std::mutex Mutex;
        ::SDL_AudioStream* Stream = nullptr;
        std::shared_ptr<const AudioClip> CurrentClip;
        std::size_t SampleCursor = 0;
        bool Looping = false;
        bool Initialized = false;
    };
}
