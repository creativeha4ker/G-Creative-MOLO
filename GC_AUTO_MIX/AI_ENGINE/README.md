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

## DiffVox CPU ITO port (experimental)

A first CPU-device port of the upstream ITO inference script is maintained at
`diffvox_cpu/ito_cpu.py`. It is derived from SonyResearch/diffvox commit
`97ae464c758346a2b1474f533639135b114c0ce4`; the upstream MIT notice is preserved
in `diffvox_cpu/UPSTREAM_LICENSE.txt`.

The port:
- defaults to `--device cpu` and replaces tensor/model CUDA transfers with device-aware transfers;
- maps regression statistics checkpoints to the selected device;
- adds `--cpu-threads` (default 2) for low-core machines;
- rejects silent reference audio before peak normalisation and clamps cosine inputs against floating-point drift.

This is a source-level port, **not yet a verified end-to-end inference engine**. It has not yet been run against the upstream checkpoint bundle, trained analysis directory, or real vocal pair. DiffVox still requires its own Python dependencies, model/config/checkpoint files, and prepared analysis data. In particular, the ITO entry point expects:
- evaluation `info.json` and `raw_params.npy`;
- training `gaussian.npz`, `feature_mask.npy`, `train_index.npy`, and `raw_params.npy`;
- the FX config and any encoder/regression checkpoints selected by the method.

Run the script from a complete DiffVox checkout (so its `modules`, `st_ito`, `loss`, and utility imports resolve), after installing that project's dependencies and preparing its assets. A short CPU smoke run should use a small `--steps` value first. The pretrained `afx-rep` encoder loader may download its checkpoint if it is not already cached; for an offline deployment, provision all required model files in advance. Do not treat a successful import or static test as proof of successful reference matching.

Static checks for the local port are included in `tests/test_diffvox_cpu_port.py`. Run all local synthetic/static checks with:

```bat
py -m unittest discover -s tests -v
```

## VST3 match-JSON import bridge

The JUCE plugin now has a **Load Match JSON** control. It accepts only schema version 1
with engine identifier `gcreative.reference-match`, validates all six supported parameter
values before applying any of them, and then notifies the host so the DAW can record the
parameter changes.

Contract:
- `reference-match-v1.schema.json` — versioned JSON schema and supported parameter ranges.
- `reference-match-example.json` — manual test fixture only; its metadata explicitly says it is not AI output.

Supported parameter mapping is currently limited to `amount`, `target`, `compression`,
`gate`, `deess`, and `output`. The plugin clamps imported values to its JUCE parameter
ranges. The file picker/import path is implemented, but the AI analyzer does not yet produce
this JSON automatically; there is no companion-process bridge yet.
