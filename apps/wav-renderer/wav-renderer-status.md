# Wav Renderer Status

## Summary
Introducing a 5 ms fade-out during voice stealing noticeably reduced audible clicks at note transitions, although some artifacts remain.

Under the tested conditions (Sine wave, 4 voices, 48 kHz), the maximum sample discontinuity at note boundaries decreased from approximately 0.4404 to 0.0190, a reduction of about 95.7%.

The peak and RMS levels remained similar, suggesting that the improvement was not simply caused by reducing the overall output volume.

Further testing is required to verify the voice-stealing implementation and investigate the remaining audio artifacts.


### `Sine Wave`
[20261226_164020.wav](./wav-evidences/20261226_164020.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `4`**
- Number of harmonics: `16` (automatically set to 1, as a sine wave only has the fundamental harmonic)
- Duration: `10 seconds`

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
[20261226_164025.wav](./wav-evidences/20261226_164025.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices: `4`**
- Number of harmonics: `16`
- Duration: `10 seconds`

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
[20261226_164028.wav](./wav-evidences/20261226_164028.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- Number of voices: `4`
- Number of harmonics: `16`
- Duration: `10 seconds`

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
[20261226_164031.wav](./wav-evidences/20261226_164031.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices**: `4`
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_213224.wav](./wav-evidences/20261220_213224.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices**: `4`
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_215443.wav](./wav-evidences/20261220_215443.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices**: `8`
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_221528.wav](./wav-evidences/20261220_221528.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices**: `12`
- Number of harmonics: `16`
- Duration: `10 seconds`

[20261220_222332.wav](./wav-evidences/20261220_222332.wav)
- Build type: `Release` (from WSL-Ubuntu)
- Sample rate: `48000 Hz`
- Engine max block size: `8192 frames`
- Offline renderer block size: `512 frames`
- **Number of voices**: `16`
- Number of harmonics: `16`
- Duration: `10 seconds`
