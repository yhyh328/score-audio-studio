#include <algorithm>
#include <cassert>
#include <cmath>
#include <set>
#include <span>

#include "score_audio_studio/dsp_core/VoiceManager.hpp"

namespace {
    using namespace score_audio_studio::dsp_core;

    constexpr double kSampleRate = 48000.0;
    constexpr std::uint32_t kFrameCount = 512;
    constexpr float kVelocity = 1.0f;
    constexpr std::size_t kMaxVoices = 16;

    constexpr OscSettings kOscSettings = {
        .waveType = WaveType::Triangle,
        .numHarmonics = 64,
        .allowAliasing = true
    };
    constexpr AdsrSettings kAdsrSettings = {
        .attack = {
            .seconds = 0.002,
            .targetGain = kVelocity
        },
        .decay = {
            .seconds = 0.8,
            .targetGain = 0.1f
        },
        .sustainSeconds = 3.0,
        .releaseSeconds = 0.2
    };

    VoiceManager manager;

    std::size_t i;
    std::uint32_t frameCount,
                  renderedSamples;
    std::uint64_t voiceKey;

    void clearBuffers
    (
        std::span<float> l,
        std::span<float> r
    ) noexcept
    {
        std::fill(std::begin(l), std::end(l), 0.0f);
        std::fill(std::begin(r), std::end(r), 0.0f);
    } // clearBuffers
}

int main()
{
    using namespace score_audio_studio::dsp_core;

    {// single-note test
        float l[kFrameCount]{};
        float r[kFrameCount]{};
        manager.prepare(
            kSampleRate,
            kMaxVoices,
            kOscSettings,
            kAdsrSettings
        );
        {// active  phase
            voiceKey = manager.noteOn(
                1,  // noteId
                69, // A4
                kVelocity
            );
            // check that a valid voice key was issued
            assert(voiceKey != 0);
            manager.render(l, r, 0, kFrameCount);
            bool hasNonZeroSample = false;
            for (i = 0; i < kFrameCount; i++) {
                if (l[i] != 0.0f || r[i] != 0.0f) {
                    hasNonZeroSample = true;
                    break;
                }
            }
            assert(hasNonZeroSample);
        }
        {// release phase
            manager.noteOff(1); // noteId
            const std::uint32_t releaseSamples =
                static_cast<std::uint32_t>(
                    std::round(
                    kSampleRate * kAdsrSettings.releaseSeconds
                ));
            std::uint32_t firstFrameCount;
            {// 1. render the first release block and verify that the release tail actually produces audio
                firstFrameCount = std::min(kFrameCount, releaseSamples);
                clearBuffers(l, r);
                manager.render(l, r, 0, firstFrameCount);
                bool hasNonZeroSample = false;
                for (i = 0; i < firstFrameCount; ++i) {
                    if (l[i] != 0.0f || r[i] != 0.0f) {
                        hasNonZeroSample = true;
                        break;
                    }
                }
                assert(hasNonZeroSample);
            }
            {// 2. advance through the rest of the release stage
                renderedSamples = firstFrameCount;
                while (renderedSamples < releaseSamples) {
                    frameCount = std::min(
                        kFrameCount,
                        releaseSamples - renderedSamples
                    );
                    clearBuffers(l, r);
                    manager.render(l, r, 0, frameCount);
                    renderedSamples += frameCount;
                }
            }
            {// 3. after enough time for Release to complete, the next block should be silent.
                clearBuffers(l ,r);
                manager.render(l, r, 0, kFrameCount);
                for (i = 0; i < kFrameCount; i++) {
                    assert(l[i] == 0.0f);
                    assert(r[i] == 0.0f);
                }
            }
        }
        {// reset test
            voiceKey = manager.noteOn(
                1,  // noteId
                69, // A4
                kVelocity
            );
            assert(voiceKey != 0);
            manager.render(l, r, 0, kFrameCount);
            bool hasNonZeroSample = false;
            for (i = 0; i < kFrameCount; i++) {
                if (l[i] != 0.0f || r[i] != 0.0f) {
                    hasNonZeroSample = true;
                    break;
                }
            }
            assert(hasNonZeroSample);
            manager.reset();
            // due to reset() it renders silence
            clearBuffers(l ,r);
            manager.render(l, r, 0, kFrameCount);
            for (i = 0; i < kFrameCount; i++) {
                assert(l[i] == 0.0f);
                assert(r[i] == 0.0f);
            }
        }
    }
    {// multiple-note test
        float l[kFrameCount]{};
        float r[kFrameCount]{};
        std::uint8_t midiNoteNumber = 69; // A4
        std::uint32_t firstFrameCount,
                      releaseSamples;
        std::array<std::uint64_t, kMaxVoices> voiceKeys{};
        std::array<std::uint32_t, kMaxVoices> noteIds{};
        manager.prepare(
            kSampleRate,
            kMaxVoices,
            kOscSettings,
            kAdsrSettings
        );
        {// active  phase
            i = 0;
            std::uint8_t numVoices;
            const std::uint32_t noteId = 1;
            while (i < kMaxVoices) {
                voiceKey = manager.noteOn(
                    noteId,
                    midiNoteNumber++,                   // A4 to C6
                    kVelocity
                );
                // check that a valid voice key was issued
                assert(voiceKey != 0);
                // chord has one note ID and several voice keys
                voiceKeys[i] = voiceKey;
                noteIds[i] = 1;
                i++;
            }
            manager.render(l, r, 0, kFrameCount);
            bool hasNonZeroSample = false;
            for (i = 0; i < kFrameCount; i++) {
                if (l[i] != 0.0f || r[i] != 0.0f) {
                    hasNonZeroSample = true;
                    break;
                }
            }
            numVoices = manager.activeVoiceCount();
            assert(numVoices == kMaxVoices);
            assert(hasNonZeroSample);
            std::set<std::uint64_t> voiceKeysSet(
                std::begin(voiceKeys), std::end(voiceKeys)
            ); // check that voice key are unique
            assert(voiceKeysSet.size() == kMaxVoices);
        }
        {// release phase
            std::uint8_t numVoices;
            const std::uint8_t noteId = 1;
            manager.noteOff(noteId);
            releaseSamples = static_cast<std::uint32_t>(
                std::round(
                    kSampleRate * kAdsrSettings.releaseSeconds
                )
            );
            {// render the first release block and verify that the release tail actually produces audio
                firstFrameCount = std::min(kFrameCount, releaseSamples);
                clearBuffers(l, r);
                manager.render(l, r, 0, firstFrameCount);
                bool hasNonZeroSample = false;
                for (i = 0; i < firstFrameCount; ++i) {
                    if (l[i] != 0.0f || r[i] != 0.0f) {
                        hasNonZeroSample = true;
                        break;
                    }
                }
                numVoices = manager.activeVoiceCount();
                assert(numVoices == kMaxVoices);
                assert(hasNonZeroSample);
            }
            {// advance through the rest of the release stage
                renderedSamples = firstFrameCount;
                while (renderedSamples < releaseSamples) {
                    frameCount = std::min(
                        kFrameCount,
                        releaseSamples - renderedSamples
                    );
                    clearBuffers(l ,r);
                    manager.render(l, r, 0, frameCount);
                    renderedSamples += frameCount;
                }
            }
            {// after enough time for Release to complete, the next block should be silent.
                clearBuffers(l ,r);
                manager.render(l, r, 0, kFrameCount);
                for (i = 0; i < kFrameCount; i++) {
                    assert(l[i] == 0.0f);
                    assert(r[i] == 0.0f);
                }
                numVoices = manager.activeVoiceCount();
                assert(numVoices == 0);
            }
            manager.reset();
        }
        {// maximum voice count is reached
            std::uint32_t noteId1 = 1,
                          noteId2 = 2;
            {// find an inactive voice
                i = 0;
                // turn kMaxVoices - 1 inactive voices to active
                while (i < kMaxVoices - 1) {
                    voiceKey = manager.noteOn( // C6
                        noteId1,
                        midiNoteNumber, kVelocity
                    );
                    // check that a valid voice key was issued
                    assert(voiceKey != 0);
                    ++i;
                }
                // count of inactive voices is one
                assert(manager.activeVoiceCount() == kMaxVoices - 1);

                // turn the inactive voice to active
                voiceKey = manager.noteOn(
                    noteId2,
                    midiNoteNumber,
                    kVelocity
                );
                assert(voiceKey != 0); // check that a valid voice key was issued
                manager.render(l, r, 0, kFrameCount);

                // all voices are active
                assert(manager.activeVoiceCount() == kMaxVoices);
                
                manager.reset();
                clearBuffers(l, r);
            }
            std::uint64_t voiceJey, voiceLey;
            {// find a releasing voice with the lowest envelope level
                i = 0;
                // turn all inactive voices to active
                while (i < kMaxVoices) {
                    voiceKey = manager.noteOn( // C6
                        static_cast<std::uint32_t>(i + 1),  // noteId
                        midiNoteNumber,
                        kVelocity
                    );
                    // check that a valid voice key was issued
                    assert(voiceKey != 0);
                    noteIds[i] = static_cast<std::uint32_t>(i + 1);
                    i++;
                }
                // all voices are active
                assert(manager.activeVoiceCount() == kMaxVoices);

                clearBuffers(l, r);
                manager.render(l, r, 0, kFrameCount);
                clearBuffers(l, r);

                // !! THE TEST BELOW REQUIRES
                // !! kSampleRate * releaseSeconds SHOULD NOT BE ZERO
                assert
                (
                    kSampleRate * kAdsrSettings.releaseSeconds
                    >
                    1e-12
                );
                std::uint32_t nextNoteId =
                    static_cast<std::uint32_t>(kMaxVoices + 1);
                for (i = 0; i < 4; i ++) {
                    if (i < 3) { // noteOff()
                        assert(manager.isVoiceActive(noteIds[i]));
                        manager.noteOff(noteIds[i]);
                        manager.render(l, r, 0, kFrameCount);
                    }
                    if (0 < i) { // noteOn()
                        voiceLey = manager.noteOn(nextNoteId, 69, kVelocity); // A4
                        // check that a valid voice key was issued
                        assert(voiceLey != 0);
                        // check that the key is not same with previous one
                        assert(voiceLey != voiceJey);

                        // this test assumes that every voice steals it's previous voice
                        const auto stealFrames = static_cast<std::uint32_t>(
                            std::round(kSampleRate * 0.005)
                        );
                        // because the current voice is being stolen,
                        // next voice is inactive
                        assert(!manager.isVoiceActive(nextNoteId));
                        // it doesn't reach to gain 0
                        manager.render(l, r, 0, stealFrames - 1);
                        // still inactive
                        assert(!manager.isVoiceActive(nextNoteId));
                        // it reaches to idle
                        manager.render(l, r, stealFrames - 1, stealFrames);
                        // finally next voice is active
                        // check a voice with the new voice is active
                        assert(manager.isVoiceActive(nextNoteId));
                        // check the previous voice is not active more
                        assert(!manager.isVoiceActive(noteIds[i - 1]));
                    }
                    nextNoteId++;
                    voiceJey = voiceKey;
                }
                manager.reset();
                clearBuffers(l, r);
            }
/** SUSPENDED!!
 * voice maanger doesn't use `voiceKey` for searching a voice.
 */
#if 0
            {// find the smallest key which means the oldest
                i = 0;
                // turn all inactive voices to active
                while (i < kMaxVoices) {
                    voiceKey = manager.noteOn( // C6
                        noteIds[i], // noteId
                        midiNoteNumber, kVelocity
                    );
                    // check that a valid voice key was issued
                    assert(voiceKey != 0);
                    voiceKeys[i++] = voiceKey;
                }
                voiceJey = std::ranges::min(voiceKeys);
                // this test calls no noteOff()
                voiceLey = manager.noteOn(
                    static_cast<std::uint32_t>(kMaxVoices + 1), // noteId
                    midiNoteNumber, kVelocity
                );
                assert(voiceJey < voiceLey);
                assert(!manager.isVoiceActive(
                    std::ranges::min(noteIds)
                ));
                assert(manager.isVoiceActive(
                    static_cast<std::uint32_t>(kMaxVoices + 1)
                ));

                manager.reset();
                clearBuffers(l, r);
            }
#endif
        }
        {// reset test
            voiceKey = manager.noteOn(
                69,     // noteId
                69,     // A4
                kVelocity
            );
            assert(voiceKey != 0);
            manager.render(l, r, 0, kFrameCount);
            bool hasNonZeroSample = false;
            for (i = 0; i < kFrameCount; i++) {
                if (l[i] != 0.0f || r[i] != 0.0f) {
                    hasNonZeroSample = true;
                    break;
                }
            }
            assert(hasNonZeroSample);
            manager.reset();
            // due to reset() it renders silence
            clearBuffers(l ,r);
            manager.render(l, r, 0, kFrameCount);
            for (i = 0; i < kFrameCount; i++) {
                assert(l[i] == 0.0f);
                assert(r[i] == 0.0f);
            }
        }
    }
    return 0;
}
