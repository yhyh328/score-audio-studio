#pragma once

#include <cstdint>
#include <string>

#include "score_audio_studio/dsp_core/AudioEngine.hpp"

class WavRenderer {

public:
    using AudioEngine =
        score_audio_studio::dsp_core::AudioEngine;
    void renderWavFile(
        AudioEngine& engine,
        const std::string& path,
        std::uint32_t totalFrames
    );

};
