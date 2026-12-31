// Offline C4 measurement using the DSP Playground build of AudioEngine.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "WavRenderer.hpp"

int main(int argc, char** argv)
{
    using namespace score_audio_studio::dsp_core;
    namespace fs = std::filesystem;
    if (argc != 3) {
        std::cerr << "Usage: c4_levels c4.bin new-output-directory\n";
        return 2;
    }
    std::ifstream file(argv[1], std::ios::binary);
    const std::vector<std::uint8_t> buffer(
        std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{});
    if (buffer.empty()) throw std::runtime_error("Missing playback buffer");

    constexpr std::uint32_t rate = 48000, block = 512, frames = 5 * rate;
    constexpr std::uint32_t noteOff = 3 * rate, releaseEnd = noteOff + 60000;
    InstSettings settings{};
    settings.numVoices = 4;
    settings.level = 1.0f;
    settings.adsrSettings = {{1.25, 1.0f}, {1.25, 0.7f}, 1.25, 1.25, EnvelopeCurve::Linear};
    auto prepare = [&](AudioEngine& engine, float gain) {
        engine.prepare(rate, 8192, gain, buffer);
        const auto events = engine.getRuntime().getEvents();
        if (events.size() != 2 || events[0].type != PlaybackEventType::noteOn ||
            events[0].partId != 1 || events[0].midiNoteNumber != 60 ||
            events[0].samplePosition != 0 || events[0].velocity != 72.0f / 127 ||
            events[1].type != PlaybackEventType::noteOff ||
            events[1].samplePosition != noteOff || events[1].noteId != events[0].noteId)
            throw std::runtime_error("Expected the 3 s C4 mf fixture");
        engine.setInstrument(1, settings);
        engine.rewind();
    };

    const fs::path dir(argv[2]);
    if (!fs::create_directory(dir)) throw std::runtime_error("Use a new WAV directory");
    std::cout << "wave,mode,float_peak,over_frames,last_nonzero_frame\n" << std::setprecision(9);
    for (const auto wave : {"Sine", "Triangle", "Square", "Sawtooth"}) {
        for (const auto& [mode, norm] : {std::pair{"SUM", NormType::SUM},
                                        std::pair{"CoeffRMS", NormType::CoeffRMS},
                                        std::pair{"SignalRMS", NormType::SignalRMS}}) {
            auto& osc = settings.oscSettings;
            osc.waveType = setWaveType(wave);
            osc.numHarmonics = osc.waveType == WaveType::Sine ? 1 : 16;
            osc.allowAliasing = false;
            osc.normType = norm;
            AudioEngine wav, probe;
            prepare(wav, 0.2f);
            WavRenderer{}.renderWavFile(wav, dir / (std::string(mode) + "_" + wave + ".wav"), frames);
            wav.reset();

            prepare(probe, 1.0f);
            float left[block], right[block], peak = 0;
            std::uint32_t over = 0, last = 0;
            for (std::uint32_t start = 0; start < frames; start += block) {
                const auto count = std::min(block, frames - start);
                probe.process(left, right, count, start);
                for (std::uint32_t i = 0; i < count; ++i) {
                    if (!std::isfinite(left[i]) || left[i] != right[i])
                        throw std::runtime_error("Invalid or unequal float channels");
                    const float amplitude = std::abs(left[i]);
                    peak = std::max(peak, amplitude);
                    if (amplitude > 1.0f) ++over;
                    if (amplitude != 0) last = start + i;
                }
            }
            probe.reset();
            if (last <= noteOff || last >= releaseEnd - 1)
                throw std::runtime_error("Missing release or nonzero tail");
            std::cout << wave << ',' << mode << ',' << peak << ',' << over << ',' << last << '\n';
        }
    }
}
