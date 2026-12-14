# DiffVox integration: CPU compatibility findings

Checked against SonyResearch/diffvox source revision 97ae464c758346a2b1474f533639135b114c0ce4.

## Finding: upstream ITO is not CPU-ready as published
The published `ito.py` calls `.cuda()` for the effects chain, feature encoders, loss modules, parameter tensors and regression model. The documented real-time effects YAML is also configured with `device: cuda`. Therefore the upstream style-transfer command cannot run on a CPU-only machine unchanged.

The user's Radeon R3 is not an NVIDIA CUDA device. Do not advertise this upstream ITO implementation as working offline on that PC until a CPU port has been implemented and benchmarked.

## Finding: the published CLI is not a simple two-WAV command
The ITO entry point expects:
1. an evaluation analysis directory containing `info.json` and `raw_params.npy` (including paired dry/wet file paths and alignment shifts),
2. a training analysis directory containing `raw_params.npy`, `feature_mask.npy`, and `train_index.npy`, plus the referenced preset/configuration assets,
3. an effects-chain config and compatible feature encoder/model assets.

The documented ITO command is:
```bash
python -W ignore ito.py <eval_analysis_dir> <train_analysis_dir> <output_dir> --config <fx_config.yaml> --method ito --encoder <encoder>
```
The published workflow uses paired dry/wet vocal material and performs inference-time optimisation. A user-facing two-file import flow still needs a preprocessing/analysis adapter to create the required metadata and align/segment audio correctly.

## CPU-port work required
- Replace hard-coded `.cuda()` calls with a single `torch.device("cpu")`-aware device selection.
- Load all tensors/checkpoints with explicit `map_location=device`.
- Move effects chain, feature encoders, losses, train parameters and input tensors to the same device.
- Remove GPU-only assumptions in configs and test every selected encoder on CPU.
- Add a small CPU smoke test using a short paired dry/wet WAV fixture.
- Benchmark runtime and peak RAM on a low-end CPU before setting default optimisation steps. The research default of 1000 steps is not assumed suitable.
- Keep analysis in a companion process, never in JUCE's audio callback.

## Proposed first integration slice
1. Vendor or pin the upstream repository at the verified revision and preserve its MIT LICENSE.
2. Build a CPU-only smoke-test environment on Windows.
3. Create a preprocessing adapter that accepts dry target + processed reference WAVs and emits the exact analysis metadata required by ITO.
4. Run a low-step ITO trial; save a versioned preset JSON only after a successful result.
5. Implement the matching JUCE DSP renderer and level-matched A/B.

## Current status
- The JUCE plugin in this repository is still a conventional DSP processor; it does not yet call DiffVox.
- No pretrained encoder/checkpoint or training-analysis assets have yet been bundled into this project.
- No AI reference-match result has yet been generated or validated.
- This note supersedes any earlier assumption that upstream DiffVox ITO can run CPU-only without modification.


## Source-level audit at the pinned revision

The following hard-coded CUDA transfers were confirmed in upstream `ito.py`:

- PCA prior: `baseline_vec` and `cov`.
- Effects chain: `fx.cuda()`.
- Regression path: `model.cuda()`, `param_stats["mu"]`, and `param_stats["std"]`.
- Encoder path: `load_param_model().cuda()`, `load_mfcc_feature_extractor().cuda()`, or `load_mir_feature_extractor().cuda()`.
- Loss path: `MultiResolutionSTFTLoss(...).cuda()`, `MLDRLoss(...).cuda()`, and `MLDRLoss(mid_side=True).cuda()`. The sum/difference STFT loss is not explicitly moved in the current source, so device placement must be made consistent rather than mechanically replacing calls.
- Training vectors: `train_params`, plus each loop's normalized dry/wet tensors and `gt_param`.

Additional portability issues found:
- The regression `param_stats.pt` loads do not consistently specify `map_location`; CPU port must use explicit CPU mapping.
- The real-time preset `presets/rt_config.yaml` still declares `device: cuda`.
- The `afx-rep` loader itself loads its checkpoint on CPU, but `ito.py` immediately moves the returned model to CUDA.
- ITO computes gradients through the effects chain for every optimisation step. CPU execution is technically plausible, but 1000 steps must not be assumed practical on a low-end processor.
- The reference peak normalisation divides by the reference peak. A silent/near-silent reference needs an explicit guard before optimisation.

## Safe porting rule

Do not perform a global text replacement of `.cuda()` with `.cpu()`. Add one device variable at the CLI boundary, pass it into model/tensor/checkpoint construction, and keep every input, parameter, model buffer, loss module, and optimiser variable on that same device. Add a CPU smoke test for each encoder/method combination actually supported. Start with a short clip and a low optimisation-step count; profile before exposing a user-facing control.


## First implementation slice added

A local forked entry point now exists at
`GC_AUTO_MIX/AI_ENGINE/diffvox_cpu/ito_cpu.py`, based on the pinned upstream
`ito.py` revision. It defaults to CPU, supports `--cpu-threads`, uses device-aware
model/tensor/loss placement, maps regression statistics to the selected device,
guards silent reference normalisation, clamps cosine inputs, and fails clearly if
all evaluation items are skipped.

Static checks live in `AI_ENGINE/tests/test_diffvox_cpu_port.py`. These checks
validate Python syntax and the absence of tensor `.cuda()` calls, but they do not
prove that every upstream FX module, encoder, checkpoint, and dataset works on CPU.
A complete inference smoke test remains blocked until the matching DiffVox dependency
set and prepared train/evaluation analysis assets are available. The port must not be
described as a working AI matcher until that smoke test succeeds on a real prepared
pair.
