#include <Artnae/Audio/AudioPlayer.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>

namespace Artnae::Audio
{
    namespace
    {
        std::uint16_t ReadU16(std::span<const std::byte> Data, std::size_t Offset)
        {
            return static_cast<std::uint16_t>(std::to_integer<std::uint16_t>(Data[Offset]) |
                (std::to_integer<std::uint16_t>(Data[Offset + 1]) << 8U));
        }

        std::uint32_t ReadU32(std::span<const std::byte> Data, std::size_t Offset)
        {
            return std::to_integer<std::uint32_t>(Data[Offset]) |
                (std::to_integer<std::uint32_t>(Data[Offset + 1]) << 8U) |
                (std::to_integer<std::uint32_t>(Data[Offset + 2]) << 16U) |
                (std::to_integer<std::uint32_t>(Data[Offset + 3]) << 24U);
        }
    }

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

    std::shared_ptr<const AudioClip> AudioClip::DecodeWav(
        std::span<const std::byte> Data, std::string& ErrorMessage)
    {
        ErrorMessage.clear();
        const auto IsTag = [&Data](std::size_t Offset, const char* Tag)
        {
            return Offset <= Data.size() && Data.size() - Offset >= 4 &&
                std::to_integer<char>(Data[Offset]) == Tag[0] &&
                std::to_integer<char>(Data[Offset + 1]) == Tag[1] &&
                std::to_integer<char>(Data[Offset + 2]) == Tag[2] &&
                std::to_integer<char>(Data[Offset + 3]) == Tag[3];
        };
        if (Data.size() < 12 || !IsTag(0, "RIFF") || !IsTag(8, "WAVE"))
        {
            ErrorMessage = "Audio data is not a valid RIFF/WAVE file.";
            return {};
        }
        const std::uint32_t RiffSize = ReadU32(Data, 4);
        if (RiffSize < 4 || static_cast<std::uint64_t>(RiffSize) + 8 > Data.size())
        {
            ErrorMessage = "WAV RIFF chunk size exceeds the supplied data.";
            return {};
        }
        const std::size_t RiffEnd = static_cast<std::size_t>(RiffSize) + 8;
        std::uint16_t Format = 0, Channels = 0, BitsPerSample = 0, BlockAlign = 0;
        std::uint32_t SampleRate = 0, ByteRate = 0;
        std::size_t DataOffset = 0, DataSize = 0;
        bool HasFormat = false;
        for (std::size_t Cursor = 12; Cursor + 8 <= RiffEnd;)
        {
            const std::uint32_t ChunkSize = ReadU32(Data, Cursor + 4);
            const std::size_t ChunkStart = Cursor + 8;
            if (ChunkSize > RiffEnd - ChunkStart)
            {
                ErrorMessage = "WAV contains a truncated chunk.";
                return {};
            }
            if (IsTag(Cursor, "fmt "))
            {
                if (ChunkSize < 16)
                {
                    ErrorMessage = "WAV format chunk is too short.";
                    return {};
                }
                Format = ReadU16(Data, ChunkStart);
                Channels = ReadU16(Data, ChunkStart + 2);
                SampleRate = ReadU32(Data, ChunkStart + 4);
                ByteRate = ReadU32(Data, ChunkStart + 8);
                BlockAlign = ReadU16(Data, ChunkStart + 12);
                BitsPerSample = ReadU16(Data, ChunkStart + 14);
                HasFormat = true;
            }
            else if (IsTag(Cursor, "data") && DataSize == 0)
            {
                DataOffset = ChunkStart;
                DataSize = ChunkSize;
            }
            const std::size_t PaddedSize = static_cast<std::size_t>(ChunkSize) + (ChunkSize & 1U);
            if (PaddedSize > RiffEnd - ChunkStart)
            {
                ErrorMessage = "WAV chunk is missing required alignment padding.";
                return {};
            }
            Cursor = ChunkStart + PaddedSize;
        }
        if (!HasFormat || DataSize == 0 || (Format != 1 && Format != 3) ||
            (Channels != 1 && Channels != 2) || SampleRate == 0 || SampleRate > 384000 ||
            (Format == 1 && BitsPerSample != 16) || (Format == 3 && BitsPerSample != 32) ||
            BlockAlign != Channels * (BitsPerSample / 8) ||
            ByteRate != SampleRate * static_cast<std::uint32_t>(BlockAlign) || DataSize % BlockAlign != 0)
        {
            ErrorMessage = "WAV must contain mono/stereo PCM16 or IEEE float32 audio.";
            return {};
        }
        const std::size_t InputFrames = DataSize / BlockAlign;
        if (InputFrames == 0 || InputFrames > 64U * 1024U * 1024U)
        {
            ErrorMessage = "WAV sample count is empty or exceeds supported limits.";
            return {};
        }
        const std::uint64_t OutputFrames =
            (static_cast<std::uint64_t>(InputFrames) * 48000U + SampleRate - 1U) / SampleRate;
        if (OutputFrames == 0 || OutputFrames > 32U * 1024U * 1024U)
        {
            ErrorMessage = "Resampled WAV exceeds supported output limits.";
            return {};
        }
        std::vector<float> Output(static_cast<std::size_t>(OutputFrames) * 2);
        const auto ReadSample = [&](std::size_t Frame, std::size_t Channel) -> float
        {
            const std::size_t Offset = DataOffset + Frame * BlockAlign + Channel * (BitsPerSample / 8);
            if (Format == 1)
            {
                const auto Value = std::bit_cast<std::int16_t>(ReadU16(Data, Offset));
                return static_cast<float>(Value) / 32768.0F;
            }
            const float Value = std::bit_cast<float>(ReadU32(Data, Offset));
            return std::isfinite(Value) ? std::clamp(Value, -1.0F, 1.0F) : 0.0F;
        };
        for (std::size_t Frame = 0; Frame < static_cast<std::size_t>(OutputFrames); ++Frame)
        {
            const double SourcePosition = static_cast<double>(Frame) * SampleRate / 48000.0;
            const std::size_t LeftFrame = std::min(static_cast<std::size_t>(SourcePosition), InputFrames - 1);
            const std::size_t RightFrame = std::min(LeftFrame + 1, InputFrames - 1);
            const float Blend = static_cast<float>(SourcePosition - static_cast<double>(LeftFrame));
            for (std::size_t Channel = 0; Channel < 2; ++Channel)
            {
                const std::size_t SourceChannel = Channels == 1 ? 0 : Channel;
                const float A = ReadSample(LeftFrame, SourceChannel);
                const float B = ReadSample(RightFrame, SourceChannel);
                Output[Frame * 2 + Channel] = A + (B - A) * Blend;
            }
        }
        return Create(std::move(Output), ErrorMessage);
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
