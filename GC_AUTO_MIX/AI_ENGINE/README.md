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

## Automatic single-vocal analysis (heuristic, not AI)

The offline analyzer now estimates conservative starting controls from one dry vocal WAV.
It measures RMS/peak level, crest factor, a low-percentile frame noise estimate, and
high-band energy. It writes a version-1 JSON preset without changing the source recording.

Install the CPU dependencies, then run:

```bat
py -m pip install -r requirements-cpu.txt
py analyze_vocal.py "C:\\Audio\\dry-vocal.wav" --output "C:\\Audio\\gcreative-auto-match.json"
```

In the VST3, choose **LOAD MATCH JSON** and select the generated file. The preset uses
the exact six supported controls and can also be checked with:

```bat
py validate_match_json.py "C:\\Audio\\gcreative-auto-match.json"
```

This is deterministic heuristic signal analysis, not machine learning, not DiffVox
reference matching, and not a substitute for listening. Its noise-floor and sibilance
estimates are approximate; inspect the output metrics, audition at a conservative mix
amount, and adjust controls by ear. A near-clipping warning means the recording should
be repaired before processing. The analyzer does not denoise, tune pitch, separate
instruments, or master a finished mix.

## Tests

From this directory run:

```bat
py -m unittest discover -s tests -v
```

The synthetic tests cover lag direction, a non-periodic delayed WAV fixture, exact estimated offset, and the WAV alignment output path. Repeating or highly periodic vocal envelopes can still create ambiguous correlation peaks; confidence is a diagnostic, not proof of correct alignment. Passing synthetic tests does not replace validation with real vocals or a Windows VST3 build.

## Current honest status

- The JUCE VST3 is a conventional DSP processor (level control, filtering, compression, gate and de-essing).
- WAV preflight and CPU same-take waveform alignment are implemented.
- A first source-level CPU-device adaptation of DiffVox ITO exists in `diffvox_cpu/ito_cpu.py`; it is experimental and has not passed an end-to-end run with the required upstream assets.
- The plugin can import a manually supplied version-1 JSON file, but no verified AI inference result is currently converted into that schema.
- There is no companion-process bridge from the plugin to the Python analyzer yet.
- No Windows VST3 build or FL Studio session has been verified in this project status.

## Inspecting a real DiffVox result (diagnostic only)

After a DiffVox ITO run has created one or more `pred_param.pth` files, inspect the model-space tensor and its parameter layout without changing or mapping it:

```bat
py inspect_diffvox_result.py "C:\\DiffVox\\output" --eval-info "C:\\DiffVox\\eval_analysis\\info.json" --output "diffvox-inspection.json"
```

Run it inside the DiffVox Python environment with PyTorch and PyYAML installed. The report includes tensor shape, element count, dtype, finite-value checks, original model parameter names/shapes, and the stored alignment shift. It deliberately marks `plugin_mapping_status` as `not_calibrated`. This tool does not infer the six plugin controls and does not generate a loadable match JSON.

## Integration blocker: DiffVox output is not the plugin JSON

The ITO entry point consumes prepared evaluation and training analysis directories. For each evaluation item it writes a PyTorch tensor named `pred_param.pth` plus `meta.yaml` and metrics. The tensor is a vector in the trained FX model's parameter space; it is **not** the six scalar controls exposed by this plugin.

Do not copy, truncate, average, or rescale that tensor into `amount`, `target`, `compression`, `gate`, `deess`, and `output`. A valid adapter requires the selected FX model's parameter names, shapes, units, and an explicit DSP-equivalence calibration against this plugin. Until that calibration exists, an AI-generated JSON file would be misleading.

The safe next integration sequence is:
1. Run ITO against a complete, compatible DiffVox model and prepared analysis bundle.
2. Inspect the exact FX config and `pred_param.pth` vector layout.
3. Identify which model parameters correspond to the plugin's six controls (if any).
4. Calibrate the mapping using rendered test signals and objective measurements.
5. Only then write the version-1 JSON and connect a companion process to JUCE.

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

## Validate a match JSON before loading it

The standard-library validator checks the exact version-1 engine identifier, numeric
schema version, supported parameter keys, finite numeric values, and each control's
allowed range. It rejects empty files and files larger than 1 MiB before parsing, matching
the VST3 importer's file-size limit. It does not create AI output or change the JSON file.

Run from this directory:

```bat
py validate_match_json.py "C:\\Audio\\my-match.json"
```

Exit code is 0 for a valid file and 2 for an invalid file. The validator is also
covered by the standard-library unit tests below.

## VST3 match-JSON import bridge

The JUCE plugin now has a **Load Match JSON** control. It accepts schema version 1
with engine identifier `gcreative.reference-match`, rejects unknown root/parameter keys
and out-of-range values, validates all six supported parameter values before applying any
of them, and then notifies the host so the DAW can record the parameter changes.
The importer rejects empty files and files larger than 1 MiB before parsing.

The DSP currently uses block RMS (not LUFS) to estimate an automatic level target, a
75 Hz high-pass filter, a broadband compressor with smoothed attack/release detection,
a level-dependent gate, and a 5.5 kHz high-frequency detector with separate attack/release
smoothing for de-essing. The de-esser and gain smoothing are
heuristic DSP controls, not a trained vocal-reference model. Always audition at a
conservative wet amount and check for consonant loss, pumping, and noise-gate chatter.

Contract:
- `reference-match-v1.schema.json` — versioned JSON schema and supported parameter ranges.
- `reference-match-example.json` — manual test fixture only; its metadata explicitly says it is not AI output.

Supported parameter mapping is currently limited to `amount`, `target`, `compression`,
`gate`, `deess`, and `output`. The plugin rejects imported values outside its JUCE parameter ranges (it does not silently
clamp them). The file picker/import path is implemented, but the AI analyzer does not yet
produce this JSON automatically; there is no companion-process bridge yet.
