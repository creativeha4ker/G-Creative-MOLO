# G-CREATIVE AUTO MIX
A JUCE 8 VST3/Standalone automatic vocal-mixing effect.

## Current processing
- Automatic block-RMS gain levelling toward a configurable target
- Gentle 75 Hz rumble high-pass
- Program-dependent compressor
- Adjustable high-frequency de-essing approximation
- Adjustable low-level gate
- Wet/dry mix and output trim

## Important
This is a real-time single-track vocal processing effect. It does not automatically mix an entire FL Studio project, separate stems, remove room noise perfectly, or guarantee a finished master. Results depend on the input recording; check peaks and listen before rendering. The de-esser and gate are lightweight DSP approximations and should be adjusted conservatively.

## Build
Windows x64 with CMake and Visual Studio 2022; JUCE 8.0.6 is fetched by CMake. Build target: GCreativeAutoMix_VST3.
