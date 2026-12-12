#include <Artnae/Audio/AudioPlayer.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace Artnae::Audio
{
    std::shared_ptr<const AudioClip> AudioClip::Create(std::vector<float> Samples,
        std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (Samples.empty() || Samples.size() % 2 != 0 ||
            !std::all_of(Samples.begin(), Samples.end(), [](float Sample) { return std::isfinite(Sample); }))
        {
            ErrorMessage = "Audio clips require nonempty interleaved stereo samples with finite values.";
            return {};
        }
        auto Clip = std::make_shared<AudioClip>();
        Clip->Samples = std::move(Samples);
        return Clip;
    }

    AudioPlayer::~AudioPlayer()
    {
        Shutdown();
    }

    bool AudioPlayer::Initialize(std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        {
            std::lock_guard Lock(Mutex);
            if (Initialized)
            {
                ErrorMessage = "Audio player is already initialized.";
                return false;
            }
        }
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        {
            ErrorMessage = SDL_GetError();
            return false;
        }
        SDL_AudioSpec Spec{};
        Spec.format = SDL_AUDIO_F32;
        Spec.channels = 2;
        Spec.freq = 48000;
        auto* NewStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
            &Spec, AudioCallback, this);
        if (NewStream == nullptr)
        {
            ErrorMessage = SDL_GetError();
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            return false;
        }
        if (!SDL_ResumeAudioStreamDevice(NewStream))
        {
            ErrorMessage = SDL_GetError();
            SDL_DestroyAudioStream(NewStream);
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            return false;
        }
        {
            std::lock_guard Lock(Mutex);
            Stream = NewStream;
            Initialized = true;
        }
        return true;
    }

    void AudioPlayer::Shutdown() noexcept
    {
        ::SDL_AudioStream* OldStream = nullptr;
        {
            std::lock_guard Lock(Mutex);
            OldStream = Stream;
            Stream = nullptr;
            Initialized = false;
        }
        if (OldStream != nullptr)
        {
            (void)SDL_PauseAudioStreamDevice(OldStream);
            (void)SDL_SetAudioStreamGetCallback(OldStream, nullptr, nullptr);
            SDL_DestroyAudioStream(OldStream);
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
        }
        std::lock_guard Lock(Mutex);
        CurrentClip.reset();
        SampleCursor = 0;
        Looping = false;
    }

    bool AudioPlayer::IsInitialized() const noexcept
    {
        std::lock_guard Lock(Mutex);
        return Initialized;
    }

    bool AudioPlayer::Play(std::shared_ptr<const AudioClip> Clip, bool Loop, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        if (!Clip || Clip->Samples.empty() || Clip->Samples.size() % 2 != 0)
        {
            ErrorMessage = "Cannot play an empty or invalid audio clip.";
            return false;
        }
        std::lock_guard Lock(Mutex);
        if (!Initialized)
        {
            ErrorMessage = "Audio player is not initialized.";
            return false;
        }
        CurrentClip = std::move(Clip);
        SampleCursor = 0;
        Looping = Loop;
        return true;
    }

    void AudioPlayer::Stop() noexcept
    {
        std::lock_guard Lock(Mutex);
        CurrentClip.reset();
        SampleCursor = 0;
        Looping = false;
    }

    void AudioPlayer::AudioCallback(void* UserData, ::SDL_AudioStream* Stream,
        int AdditionalAmount, int TotalAmount)
    {
        (void)TotalAmount;
        auto& Player = *static_cast<AudioPlayer*>(UserData);
        constexpr std::size_t ScratchSamples = 4096;
        std::array<float, ScratchSamples> Scratch{};
        std::lock_guard Lock(Player.Mutex);
        std::size_t Remaining = AdditionalAmount > 0
            ? static_cast<std::size_t>(AdditionalAmount) / sizeof(float) : 0;
        while (Remaining > 0)
        {
            const std::size_t Count = std::min(Remaining, Scratch.size());
            for (std::size_t Index = 0; Index < Count; ++Index)
            {
                float Sample = 0.0F;
                if (Player.CurrentClip && !Player.CurrentClip->Samples.empty())
                {
                    if (Player.SampleCursor >= Player.CurrentClip->Samples.size())
                    {
                        if (Player.Looping) Player.SampleCursor = 0;
                        else Player.SampleCursor = Player.CurrentClip->Samples.size();
                    }
                    if (Player.SampleCursor < Player.CurrentClip->Samples.size())
                    {
                        Sample = std::clamp(Player.CurrentClip->Samples[Player.SampleCursor++], -1.0F, 1.0F);
                    }
                }
                Scratch[Index] = Sample;
            }
            const int Bytes = static_cast<int>(Count * sizeof(float));
            if (!SDL_PutAudioStreamData(Stream, Scratch.data(), Bytes)) break;
            Remaining -= Count;
        }
    }
}
