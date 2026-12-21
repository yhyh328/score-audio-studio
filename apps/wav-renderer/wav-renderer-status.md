# Wav Renderer Status

## Summary
- The Wav Renderer currently produces clicking noises during playback.
- It occurs when playback advances to the next event.
- Clicking noises decrease as `Number of voices`, without ever reaching zero.
- Increasing the number of voices generally reduces waveform discontinuities at note transitions, with no further change observed between 12 and 16 voices in the current test. However, audible artifacts remain. Possible contributing factors include voice transitions, overlapping release tails, and output clipping caused by accumulated polyphonic gain. Further testing is required to isolate the causes.


### `Sine Wave`
[20261220_213208.wav](./wav-evidences/20261220_213208.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `4`**
- Number of harmonics: `16` (automatically set to 1, as a sine wave only has the fundamental harmonic)
- Duration: `10 seconds`

[20261220_215336.wav](./wav-evidences/20261220_215336.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `8`**
- Number of harmonics: `16` (automatically set to 1, as a sine wave only has the fundamental harmonic)
- Duration: `10 seconds`

[20261220_221345.wav](./wav-evidences/20261220_221345.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `12`**
- Number of harmonics: `16` (automatically set to 1, as a sine wave only has the fundamental harmonic)
- Duration: `10 seconds`

[20261220_222316.wav](./wav-evidences/20261220_222316.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `16`**
- Number of harmonics: `16` (automatically set to 1, as a sine wave only has the fundamental harmonic)
- Duration: `10 seconds`

### `Triangle Wave`
[20261220_213217.wav](./wav-evidences/20261220_213217.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `4`**
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_215359.wav](./wav-evidences/20261220_215359.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `8`**
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_221520.wav](./wav-evidences/20261220_221520.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `12`**
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_222322.wav](./wav-evidences/20261220_222322.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `16`**
- Number of harmonics: `16`
- Duration: `10 seconds`

### `Square Wave`
[20261220_213221.wav](./wav-evidences/20261220_213221.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- Number of voices: `4`
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_215433.wav](./wav-evidences/20261220_215433.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `8`**
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_221524.wav](./wav-evidences/20261220_221524.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `12`**
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_222327.wav](./wav-evidences/20261220_222327.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `16`**
- Number of harmonics: `16`
- Duration: `10 seconds`

### `Sawtooth Wave`
[20261220_213224.wav](./wav-evidences/20261220_213224.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- Number of voices: `4`
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_215443.wav](./wav-evidences/20261220_215443.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- Number of voices: `8`
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_221528.wav](./wav-evidences/20261220_221528.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- Number of voices: `12`
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_222332.wav](./wav-evidences/20261220_222332.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- Number of voices: `16`
- Number of harmonics: `16`
- Duration: `10 seconds`
