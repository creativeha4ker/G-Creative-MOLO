# G-CREATIVE AUTO MIX — AI engine workspace

## First implemented slice: WAV input preflight

The first two-file workflow check is available as `cpu_preflight.py`. It uses only the Python standard library and does not need CUDA, PyTorch, or an internet connection.

From Windows Command Prompt:

```bat
py cpu_preflight.py "C:\\Audio\\dry-vocal.wav" "C:\\Audio\\processed-reference.wav" --json
```

Inputs must be uncompressed PCM WAV, mono or stereo, 16/24/32-bit, at least 16 kHz, and at least two seconds long. The two files must have the same sample rate and durations within 250 ms. This is an initial safety/format check, not waveform alignment or AI analysis.


## Second implemented slice: CPU waveform alignment

Install the small audio-analysis dependencies from this folder:

```bat
py -m pip install -r requirements-cpu.txt
```

For two files from the **same performance/take**, run:

```bat
py align_pair.py "C:\\Audio\\dry-vocal.wav" "C:\\Audio\\processed-reference.wav" --output-dir aligned
```

The script:
- reads PCM/float WAV through SoundFile,
- resamples both files to 44.1 kHz on CPU,
- compares 20 ms RMS envelopes to estimate a coarse offset,
- trims both files to the shared region,
- writes 24-bit PCM WAV files and a JSON report including confidence.

If confidence is low, check that the files really are the same take before using
`--force-low-confidence`. Do not use this alignment step for two unrelated
performances: matching their envelopes cannot make different performances equivalent.
The operation does not time-stretch, denoise, or perform AI inference.

SciPy's cross-correlation/lag concepts are used for signal alignment; see
[the SciPy correlate documentation](https://docs.scipy.org/doc/scipy/reference/generated/scipy.signal.correlate.html).

## Current honest status

- The JUCE VST3 is still a conventional DSP processor.
- The preflight utility validates input files; `align_pair.py` now estimates offset and trims a same-take dry/wet pair.
- DiffVox ITO has not yet been ported to CPU or integrated.
- The published ITO flow still requires prepared analysis/training assets; two WAV paths alone are not sufficient.
- Do not display an “AI matched” status until a real inference run succeeds.

## Next engineering milestones

1. Validate alignment on real same-take dry/wet vocal pairs and tune confidence thresholds.
2. Port DiffVox ITO and selected feature encoder to CPU; test on a short fixture.
3. Produce a versioned effect-parameter JSON from a verified inference run.
4. Add a companion-process bridge from the JUCE plugin to the analyzer.
5. Map the resulting parameters into the real-time JUCE DSP chain and validate A/B level matching.
