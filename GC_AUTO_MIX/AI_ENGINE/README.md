# G-CREATIVE AUTO MIX — AI engine workspace

## CPU input validation

The WAV preflight utility checks file readability and basic format constraints using only Python's standard library:

```bat
py cpu_preflight.py "C:\\Audio\\dry-vocal.wav" "C:\\Audio\\processed-reference.wav" --json
```

Both inputs must be uncompressed PCM WAV, mono or stereo, 16/24/32-bit, at least 16 kHz, and at least two seconds long. Different sample rates and durations are allowed at this stage: they are reported as advisories because the alignment stage resamples both files and trims their common region. This is not AI analysis.

## CPU waveform alignment

Install dependencies from this folder:

```bat
py -m pip install -r requirements-cpu.txt
```

For two files from the **same performance/take**:

```bat
py align_pair.py "C:\\Audio\\dry-vocal.wav" "C:\\Audio\\processed-reference.wav" --output-dir aligned
```

The script reads WAV through SoundFile, resamples to 44.1 kHz on CPU, compares 20 ms RMS envelopes to estimate a coarse offset, trims to the shared region, and writes 24-bit PCM WAV files plus a JSON report with confidence. Low-confidence matches are rejected unless explicitly overridden. Do not use it for unrelated performances. It does not time-stretch, denoise, or perform AI inference.

Then optionally validate the aligned output pair:

```bat
py cpu_preflight.py "aligned\\dry_aligned_44100.wav" "aligned\\reference_aligned_44100.wav" --json
```

## Tests

From this directory run:

```bat
py -m unittest discover -s tests -v
```

The synthetic tests cover lag direction, a non-periodic delayed WAV fixture, exact estimated offset, and the WAV alignment output path. Repeating or highly periodic vocal envelopes can still create ambiguous correlation peaks; confidence is a diagnostic, not proof of correct alignment. Passing synthetic tests does not replace validation with real vocals or a Windows VST3 build.

## Current honest status

- The JUCE VST3 is a conventional DSP processor (level control, filtering, compression, gate and de-essing).
- WAV preflight and CPU same-take waveform alignment are implemented.
- DiffVox ITO has not yet been ported to CPU or integrated.
- The published ITO flow requires prepared analysis/training assets; two WAV paths alone are insufficient.
- No AI-generated reference-match result or VST3-to-analyzer bridge exists yet. Do not show an “AI matched” status until real inference succeeds.

## Remaining engineering milestones

1. Validate alignment on real same-take dry/wet pairs and tune confidence thresholds.
2. Port DiffVox ITO and its feature encoder to CPU; run a short fixture.
3. Produce a versioned effect-parameter JSON from verified inference.
4. Add a companion-process bridge from JUCE to the analyzer.
5. Map verified parameters into JUCE DSP and validate A/B level matching.
6. Build and test the VST3 in FL Studio on Windows.
