# G-CREATIVE AUTO MIX — AI engine workspace

## First implemented slice: WAV input preflight

The first two-file workflow check is available as `cpu_preflight.py`. It uses only the Python standard library and does not need CUDA, PyTorch, or an internet connection.

From Windows Command Prompt:

```bat
py cpu_preflight.py "C:\\Audio\\dry-vocal.wav" "C:\\Audio\\processed-reference.wav" --json
```

Inputs must be uncompressed PCM WAV, mono or stereo, 16/24/32-bit, at least 16 kHz, and at least two seconds long. The two files must have the same sample rate and durations within 250 ms. This is an initial safety/format check, not waveform alignment or AI analysis.

## Current honest status

- The JUCE VST3 is still a conventional DSP processor.
- The preflight utility validates input files only.
- DiffVox ITO has not yet been ported to CPU or integrated.
- The published ITO flow still requires prepared analysis/training assets; two WAV paths alone are not sufficient.
- Do not display an “AI matched” status until a real inference run succeeds.

## Next engineering milestones

1. Add waveform alignment and resampling in the analysis adapter.
2. Port DiffVox ITO and selected feature encoder to CPU; test on a short fixture.
3. Produce a versioned effect-parameter JSON from a verified inference run.
4. Add a companion-process bridge from the JUCE plugin to the analyzer.
5. Map the resulting parameters into the real-time JUCE DSP chain and validate A/B level matching.
