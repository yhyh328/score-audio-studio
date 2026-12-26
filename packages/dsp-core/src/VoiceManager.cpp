#include <cassert>

#include "score_audio_studio/dsp_core/VoiceManager.hpp"

namespace score_audio_studio::dsp_core {

void VoiceManager::prepare(
    const double sampleRate,
    const std::size_t maxVoices,
    const OscSettings& oscSettings,
    const AdsrSettings& adsrSettings
) noexcept
{
    assert(0 < sampleRate && std::isfinite(sampleRate));
    sampleRate_ = sampleRate;
    maxVoices_ = maxVoices;
    voices_.resize(maxVoices);
    for (Voice& voice: voices_) {
        voice.prepare(
            sampleRate,
            oscSettings,
            adsrSettings
        );
    }
}  // VoiceManager::prepare

std::uint64_t VoiceManager::noteOn(
    const std::uint32_t noteId,
    const std::uint8_t midiNoteNumber,
    const float velocity
) noexcept
{
    /**
     * noteOn() returns the voice key 
     * required to match the corresponding noteOff()
     */
    Voice* voice = allocate();
    if (voice == nullptr) {
        return 0; // No voice available for this note
    }
    const std::uint64_t key = voiceKey_++;
    if (voice->isActive()) {
        voice->stealVoice(
            key,
            noteId,
            midiNoteNumber,
            velocity
        );
    } else {
        voice->noteOn(
            key,
            noteId,
            midiNoteNumber,
            velocity
        );
    }
    return key;
}  // VoiceManager::noteOn

Voice* VoiceManager::allocate() noexcept
{
    /**
     * Voice allocation order:
     *
     * 1. Use an inactive voice.
     * 2. Use a releasing voice with the lowest envelope level.
     * 3. Steal the oldest active voice.
     *
     * Ties are resolved by choosing the highest storage index
     * for deterministic behavior.
     */

    std::size_t i, j;

    // 1. find an inactive voce
    for (Voice& voice: voices_) {
        if
        (
            !voice.isActive()
            &&
            !voice.isReleasing()
        )
        {
            return &voice;
        }
    }

    // 2. find a releasing voice with the lowest envelope level
    // 　⇒ the selected voice is still active
    j = maxVoices_;
    float lowestLevel = 1.0f;
    for (i = 0; i < maxVoices_; ++i) {
        const Voice& voice = voices_[i];
        if (voice.hasNextNote()) {
            continue;
        }
        const bool isReleasing = voice.isReleasing();
        const float level = voice.getLevel();
        if (isReleasing && level <= lowestLevel) {
            j = i;
            lowestLevel = level;
        }
    }
    if (j < maxVoices_) {
        Voice& voice = voices_[j];
        return &voice;
    }

    // 3. find the smallest key, which means the oldest
    // 　⇒ replace the next voice with the oldest one
    // 　⇒ the selected voice is still active
    j = maxVoices_;
    std::uint64_t oldestKey = 0xffff'ffff'ffff'ffffULL;
    for (i = 0; i < maxVoices_; ++i) {
        const Voice& voice = voices_[i];
        if (voice.hasNextNote()) {
            continue;
        }
        const std::uint64_t voiceKey = voice.getKey();
        if (voiceKey <= oldestKey) {
            j = i;
            oldestKey = voiceKey;
        }
    }
    Voice& voice = voices_[j];
    if (j < maxVoices_) {
        return &voice;
    }
    return nullptr;
}  // VoiceManager::allocate

void VoiceManager::render(
    float* left,
    float* right,
    const std::uint32_t startFrame,
    const std::uint32_t endFrame
) noexcept
{
    for (Voice& voice : voices_) {
        if (voice.isActive()) {
            voice.render(
                left,
                right,
                startFrame,
                endFrame
            );
        }
    }
}  // VoiceManager::render

void VoiceManager::noteOff(
    const std::uint32_t noteId
) noexcept
{
    while (true) {
        Voice* voice = findVoice(noteId);
        if (voice == nullptr) {
            break;
        }
        assert
        (
            voice->isActive()
            &&
            !voice->isReleasing()
        );
        voice->noteOff();
    }
}  // VoiceManager::noteOff

Voice* VoiceManager::findVoice(
    const std::uint32_t noteId
) noexcept
{
    for (Voice& voice : voices_) {
        if (
            voice.getNoteId() == noteId
            &&
            voice.isActive()
            &&
            !voice.isReleasing()
        ) {
            return &voice;
        }
    }
    return nullptr;
}  // VoiceManager::findVoice

void VoiceManager::reset() noexcept
{
    for (Voice& voice : voices_) {
        voice.reset();
    }
}  // VoiceManager::reset

std::uint8_t VoiceManager::activeVoiceCount()
const noexcept
{
    std::uint8_t res = 0;
    for (const Voice& voice : voices_) {
        if (voice.isActive()) res++;
    }
    return res;
}  // VoiceManager::activeVoiceCount

bool VoiceManager::isVoiceActive(
    const std::uint32_t noteId
) noexcept
{
    Voice* voice = findVoice(noteId);
    if (voice != nullptr && voice->isActive()) {
        return true;
    }
    return false;
}  // VoiceManager::isVoiceActive

}  // namespace
