# G-Creative MOLO S VST3

Windows VST3 instrument project for FL Studio.

## Source files required

Upload the contents of the supplied `G-Creative_MOLO_S_VST3_Project_v2.zip` into this repository, preserving the top-level folder name `GC_MOLO_S_VST3`.

The repository should contain:

- `GC_MOLO_S_VST3/CMakeLists.txt`
- `GC_MOLO_S_VST3/Source/`
- `GC_MOLO_S_VST3/Resources/MOLO_S.wav`
- `GC_MOLO_S_VST3/Resources/MoloInstrument.png`
- `GC_MOLO_S_VST3/installer/GCreativeMoloS.iss`

After these files are committed, GitHub Actions will build the Windows VST3 and installer. Open the **Actions** tab, select **Build G-Creative MOLO S**, and download the artifact from a successful run.

Note: the sample-based instrument currently uses the supplied MOLO S recording as its root sample and transposes it across MIDI notes.
