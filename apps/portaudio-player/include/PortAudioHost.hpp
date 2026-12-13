#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <portaudio.h>
#include <span>
#include <vector>

#include "score_audio_studio/dsp_core/AudioEngine.hpp"

class PortAudioHost {

using AudioEngine = score_audio_studio::dsp_core::AudioEngine;

public:
    PortAudioHost();
    ~PortAudioHost() noexcept;
    PortAudioHost(const PortAudioHost&) = delete;
    PortAudioHost& operator=(const PortAudioHost&) = delete;
    PortAudioHost(PortAudioHost&&) = delete;
    PortAudioHost& operator=(PortAudioHost&&) = delete;
    void prepare(
        AudioEngine& engine,
        const double sampleRate,
        const std::uint32_t maxBlockSize,
        const float masterGain,
        const std::vector<std::uint8_t> buffer,
        const unsigned long frameCount
    );
    void play();
    void pause();
    void stop();
#ifdef DSP_PLAYGROUND
    [[nodiscard]]
    std::uint64_t getOutputUnderflowCount() const noexcept;
    void resetOutputUnderflowCount() noexcept;

    static constexpr std::size_t waveformSize = 512;
    void copyWaveForm(
        std::span<float, waveformSize> leftDestination,
        std::span<float, waveformSize> rightDestination
    ) const noexcept;
#endif
private:
    AudioEngine* engine_{nullptr};
    PaStream* stream_{nullptr};
    PaStreamParameters outputParams_{};
    bool portaudioInitialized_{false};
    bool paused_{false};

    const int numChannels_{2}; // engine renders stereo non-interleaved
    unsigned long frameCount_{};
    std::uint32_t blockStartFrame_{0};

    static int streamCallback(
        const void *input,
        void *output,
        unsigned long frameCount,
        const PaStreamCallbackTimeInfo* timeInfo,
        PaStreamCallbackFlags statusFlags,
        void *userData
    );
#ifdef DSP_PLAYGROUND
    std::atomic<std::uint64_t> outputUnderflowCount_{0};

    std::array<std::atomic<float>, waveformSize> leftWaveform_{};
    std::array<std::atomic<float>, waveformSize> rightWaveform_{};
    std::atomic<std::size_t> waveformWriteIndex_{0};
#endif
};
