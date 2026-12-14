# G-CREATIVE AUTO MIX
A JUCE 8 VST3/Standalone automatic vocal-mixing effect.

## Current processing
- Automatic block-RMS gain levelling toward a configurable target
- Gentle 75 Hz rumble high-pass
- Program-dependent compressor
- Adjustable high-frequency de-essing approximation
- Adjustable low-level gate
- Three-band tone EQ: low shelf (120 Hz), mid bell (1.2 kHz), and high shelf (8 kHz), each ±12 dB
- Linked-stereo sample-peak safety limiter with a -1 dBFS ceiling (not a true-peak limiter)
- Wet/dry mix and output trim
- AUTO MIX bypass retains the manual EQ, output trim, and safety limiter

## Reference-match analyzer
The optional Python WAV analyzer creates a conservative version-1 reference-match JSON preset for the six supported mix controls. It uses deterministic signal measurements and heuristics; it is not a trained AI model and does not process audio in real time. The three EQ controls are plugin-only and are not part of the version-1 JSON preset.

## Important
This is a real-time single-track vocal processing effect. It does not automatically mix an entire FL Studio project, separate stems, remove room noise perfectly, or guarantee a finished master. Results depend on the input recording; check peaks and listen before rendering. The de-esser and gate are lightweight DSP approximations and should be adjusted conservatively. The limiter controls sample peaks only; it is not a true-peak or loudness-normalization processor.

## Build
Windows x64 with CMake and Visual Studio 2022; JUCE 8.0.6 is fetched by CMake. Build target: GCreativeAutoMix_VST3.

## Included starter presets
The `Presets/` folder contains three conservative version-1 match JSON starting points:
- `Gospel_Vocal_v1.json` — general lead-gospel vocal starting point
- `Hausa_Afro_Vocal_v1.json` — lead vocal starting point for Hausa Afro arrangements
- `Choir_Vocal_v1.json` — gentler starting point for choir sections

To use one, open the VST3 in FL Studio and click **LOAD MATCH JSON**, then select the preset file. Use **SAVE MATCH JSON** to export the current six version-1 mix controls as a portable JSON file that can be loaded into another session or shared. These presets set the six version-1 dynamics/level controls only; they do not set the three EQ bands. They are starting points, not automatic genre detection or guaranteed mix settings. Adjust by listening to the actual recording and check the output level.

## Built-in plugin presets
The plugin editor includes a preset selector for **Gospel Vocal**, **Hausa Afro Vocal**, and **Choir Vocal**. Selecting a built-in preset updates the six version-1 mix controls and the three EQ bands. These are conservative starting points, not genre detection or guaranteed final settings. Always audition the vocal in the full arrangement and adjust to taste.
