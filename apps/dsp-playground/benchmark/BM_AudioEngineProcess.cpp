#include <benchmark/benchmark.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <vector>

#include "score_audio_studio/dsp_core/AudioEngine.hpp"
#include "score_audio_studio/dsp_core/Instruments.hpp"
#include "score_audio_studio/playback_runtime/PlaybackEvent.hpp"

namespace {

namespace dsp_core = score_audio_studio::dsp_core;
namespace playback_runtime = score_audio_studio::playback_runtime;

// Temporarily hardcoded
constexpr double kSampleRate = 48'000.0;
constexpr std::uint32_t kMaxBlockSize = 4096;
constexpr float kMasterGain = 0.1f;
constexpr std::size_t kVoiceCount = 16;

std::vector<std::uint8_t> makePlaybackBuffer()
{
    using Event = playback_runtime::PlaybackEvent;
    using EventType = dsp_core::PlaybackEventType;

    constexpr std::uint32_t noteOffFrame =
        static_cast<std::uint32_t>(kSampleRate);
    constexpr std::array<Event, 8> events {{
        {EventType::noteOn, 60, 1, 1, 0, 0.8f},
        {EventType::noteOn, 64, 1, 2, 0, 0.8f},
        {EventType::noteOn, 67, 1, 3, 0, 0.8f},
        {EventType::noteOn, 72, 1, 4, 0, 0.8f},
        {EventType::noteOff, 60, 1, 1, noteOffFrame, 0.0f},
        {EventType::noteOff, 64, 1, 2, noteOffFrame, 0.0f},
        {EventType::noteOff, 67, 1, 3, noteOffFrame, 0.0f},
        {EventType::noteOff, 72, 1, 4, noteOffFrame, 0.0f}
    }};

    constexpr std::size_t headerSize = 24;
    std::vector<std::uint8_t> buffer(
        headerSize + events.size() * sizeof(Event),
        std::uint8_t{0}
    );

    buffer[0] = 0x53; // S
    buffer[1] = 0x41; // A
    buffer[2] = 0x53; // S
    buffer[3] = 0x42; // B
    buffer[4] = 1;    // format version
    buffer[6] = static_cast<std::uint8_t>(headerSize);

    std::memcpy(buffer.data() + 8, &kSampleRate, sizeof(kSampleRate));

    const std::uint32_t eventCount =
        static_cast<std::uint32_t>(events.size());
    const std::uint32_t eventSize = sizeof(Event);
    std::memcpy(buffer.data() + 16, &eventCount, sizeof(eventCount));
    std::memcpy(buffer.data() + 20, &eventSize, sizeof(eventSize));
    std::memcpy(
        buffer.data() + headerSize,
        events.data(),
        events.size() * sizeof(Event)
    );

    return buffer;
}

dsp_core::InstSettings makeBenchmarkInstrument()
{
    return {
        .id = "benchmark-instrument",
        .numVoices = kVoiceCount,
        .oscSettings = {
            .waveType = dsp_core::WaveType::Sine,
            .numHarmonics = 1,
            .allowAliasing = false
        },
        .adsrSettings = {
            .attack = {
                .seconds = 0.01,
                .targetGain = 1.0f
            },
            .decay = {
                .seconds = 0.1,
                .targetGain = 0.7f
            },
            .sustainSeconds = 0.5,
            .releaseSeconds = 0.2,
            .curve = dsp_core::EnvelopeCurve::Linear
        },
        .pan = 0.0f,
        .level = 1.0f
    };
}

void BM_AudioEngineProcess(benchmark::State& state)
{
    const auto frameCount = static_cast<std::uint32_t>(
        state.range(0)
    );

    const std::vector<std::uint8_t> playbackBuffer =
        makePlaybackBuffer();

    dsp_core::AudioEngine engine;
    engine.prepare(
        kSampleRate,
        kMaxBlockSize,
        kMasterGain,
        playbackBuffer
    );

    const std::span<const playback_runtime::PlaybackEvent> events =
        engine.getRuntime().getEvents();

    if (events.empty()) {
        state.SkipWithError("The benchmark score has no playback events");
        return;
    }

    std::uint16_t maximumPartId = 0;
    for (const playback_runtime::PlaybackEvent& event : events) {
        maximumPartId = std::max(maximumPartId, event.partId);
    }

    if (maximumPartId == 0) {
        state.SkipWithError("The benchmark score has an invalid part ID");
        return;
    }

    const dsp_core::InstSettings instrument =
        makeBenchmarkInstrument();

    // AudioEngine indexes instruments by partId - 1. Fill every slot so
    // non-contiguous score part IDs cannot leave null instrument entries.
    for (std::uint16_t partId = 1; partId <= maximumPartId; ++partId) {
        engine.setInstrument(partId, instrument);
    }

    const std::uint32_t releaseTailFrames =
        static_cast<std::uint32_t>(kSampleRate);
    const std::uint32_t totalFrames =
        events.back().samplePosition + releaseTailFrames;

    std::vector<float> left(kMaxBlockSize);
    std::vector<float> right(kMaxBlockSize);
    std::uint32_t blockStartFrame = 0;

    for (auto _ : state) {
        engine.process(
            left.data(),
            right.data(),
            frameCount,
            blockStartFrame
        );

        benchmark::DoNotOptimize(left.data());
        benchmark::DoNotOptimize(right.data());
        benchmark::ClobberMemory();

        blockStartFrame += frameCount;

        if (totalFrames <= blockStartFrame + frameCount) {
            state.PauseTiming();
            engine.rewind();
            blockStartFrame = 0;
            state.ResumeTiming();
        }
    }

    state.SetItemsProcessed(
        state.iterations() *
        static_cast<std::int64_t>(frameCount)
    );

    state.counters["deadline_us"] =
        1'000'000.0 * static_cast<double>(frameCount) /
        kSampleRate;

    engine.reset();
}

BENCHMARK(BM_AudioEngineProcess)
    ->Arg(256)
    ->Arg(512)
    ->Arg(1024)
    ->Arg(2048)
    ->Arg(4096)
    ->Unit(benchmark::kMicrosecond);

}  // namespace
