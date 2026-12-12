#pragma once

#include <Artnae/Math/Vector3.hpp>

#include <memory>
#include <cstdint>
#include <cstddef>
#include <span>
#include <mutex>
#include <string>
#include <vector>

struct SDL_AudioStream;

namespace Artnae::Audio
{
    using PlaybackId = std::uint64_t;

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
        [[nodiscard]] bool PlayVoice(std::shared_ptr<const AudioClip> Clip, bool Loop,
            float Volume, Math::Vector3 Position, PlaybackId& Id, std::string& ErrorMessage);
        [[nodiscard]] bool StopVoice(PlaybackId Id) noexcept;
        [[nodiscard]] bool SetVoicePosition(PlaybackId Id, Math::Vector3 Position) noexcept;
        [[nodiscard]] bool SetListenerPosition(Math::Vector3 Position) noexcept;
        [[nodiscard]] bool SetListenerRight(Math::Vector3 Right) noexcept;
        void Stop() noexcept;

    private:
        static constexpr std::size_t MaximumVoices = 128;
        static void AudioCallback(void* UserData, ::SDL_AudioStream* Stream,
            int AdditionalAmount, int TotalAmount);
        mutable std::mutex Mutex;
        ::SDL_AudioStream* Stream = nullptr;
        struct Voice
        {
            PlaybackId Id = 0;
            std::shared_ptr<const AudioClip> Clip;
            std::size_t SampleCursor = 0;
            bool Looping = false;
            float Volume = 1.0F;
            Math::Vector3 Position{};
        };
        std::vector<Voice> Voices;
        Math::Vector3 ListenerPosition{};
        Math::Vector3 ListenerRight{1.0F, 0.0F, 0.0F};
        PlaybackId NextPlaybackId = 1;
        bool Initialized = false;
    };
}
