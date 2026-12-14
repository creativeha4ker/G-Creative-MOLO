# G-CREATIVE AI Reference Match — Engineering Plan

## Goal
Add an offline reference-matching workflow to the JUCE VST3 plugin. The user supplies:
- a dry target vocal (the vocal to process), and
- a processed reference vocal (the desired effects character).

The analysis stage estimates an effects configuration for the target vocal. The VST3 then applies that configuration in real time.

## Research basis
The implementation will evaluate SonyResearch/diffvox and its inference-time optimisation work:
- DiffVox models a vocal chain with six-band parametric EQ, dynamics control, stereo delay and FDN reverb.
- The associated style-transfer method optimises the effects parameters so processed target audio approaches the reference's audio-feature representation, with a Gaussian prior to discourage implausible settings.
- The published workflow is Python/PyTorch-based. It is not an ONNX model that can simply be loaded into a JUCE plug-in.
- Upstream source is MIT licensed; preserve its copyright and license notices if code is incorporated.

Upstream:
- https://github.com/SonyResearch/diffvox
- https://arxiv.org/abs/2504.14735
- https://arxiv.org/abs/2505.11315

## Proposed architecture
1. **Offline Analyzer (separate process):** a local Python/PyTorch companion executable performs reference analysis when the user presses Analyze. It must not run inference on the audio callback thread.
2. **Audio inputs:** import dry target and processed reference WAV files. Validate duration, sample rate, channel layout, clipping and silence. Resample/collapse to the analysis format where required.
3. **Parameter fitting:** run the DiffVox-compatible inference-time optimisation using CPU as the baseline. Begin with a reduced iteration count and expose progress/cancel. Do not assume the published GPU-oriented configuration will be fast on low-end CPUs.
4. **Preset interchange:** analyzer writes a versioned JSON preset containing the estimated parameters, analysis metadata and provenance. The plug-in validates ranges and version before applying it.
5. **JUCE renderer:** implement a matching real-time effect chain in C++ (EQ, compressor/expander, delay, reverb, dry/wet, output protection). Keep all allocations, file I/O, model execution and optimisation off the audio thread.
6. **A/B and safety:** provide bypass, level-matched A/B, wet amount, output meter and a conservative default. Never overwrite the user's dry recording.
7. **Packaging:** ship the plug-in and companion analyzer as one Windows installer, including third-party notices and model/preset assets only where redistribution terms allow.

## Important technical limits
- This is **reference effects-style matching**, not source separation, automatic pitch correction, or a guarantee of identical timbre. The reference's singer, microphone, room, performance and arrangement are not recreated.
- The upstream method's research setup uses paired dry/wet material for preset retrieval and a feature-space optimisation workflow for style transfer. The exact inference path and required encoder/checkpoint assets must be verified before claiming an end-to-end implementation.
- The public README lists PyTorch, torchaudio, librosa, torchlpc, torchcomp, torch_fftconv, torchlibrosa, auraloss and other dependencies. A CPU-only Windows package therefore needs dependency/build testing and may be substantial.
- The published reference implementation uses 44.1 kHz and a mono-in/stereo-out vocal chain in its documented real-time configuration. Validate stereo and other sample-rate handling explicitly.
- The current JUCE processor is a conventional DSP auto-level/compression/de-essing chain. It is not yet connected to DiffVox or any AI inference engine.

## Milestones
- [ ] Verify upstream source revision, license notices, model/checkpoint availability and redistribution rights.
- [ ] Build and run upstream inference on a known dry/reference WAV pair on Windows CPU.
- [ ] Record runtime, memory use and parameter stability on the target PC class.
- [ ] Define and test the versioned JSON preset schema.
- [ ] Implement and unit-test the JUCE renderer against reference outputs.
- [ ] Add Analyze/Cancel/Progress and A/B UI.
- [ ] Build the VST3 and companion installer in GitHub Actions.
- [ ] Test in FL Studio 21 with real vocal recordings.

## Acceptance criteria
- No network access is required after installation and required assets are present.
- The audio callback never performs analysis, file I/O, memory-heavy allocation or blocking IPC.
- The analyzer returns a valid, bounded preset or a clear error; it never silently falls back while claiming AI matching.
- A/B comparison is level-matched and the user can bypass or reset the result.
- Build artifacts are produced only after the full Windows build and packaging steps pass.
