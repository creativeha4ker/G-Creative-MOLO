#!/usr/bin/env python3
"""Heuristic offline vocal analyzer that emits a G-Creative v1 match preset.

This is deterministic signal analysis, not a trained AI model or reference matcher.
It never modifies the source WAV.
"""
from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
import sys

import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt


def _db(value: float) -> float:
    return 20.0 * math.log10(max(float(value), 1.0e-12))


def analyze_vocal(path: Path) -> dict:
    audio, sample_rate = sf.read(str(path), dtype="float32", always_2d=True)
    if audio.ndim != 2 or audio.shape[1] not in (1, 2):
        raise ValueError("Input must be mono or stereo PCM/float WAV.")
    if sample_rate < 16000:
        raise ValueError("Sample rate must be at least 16000 Hz.")
    if audio.shape[0] < sample_rate * 2:
        raise ValueError("Vocal recording must be at least 2 seconds long.")
    if not np.isfinite(audio).all():
        raise ValueError("Audio contains NaN or infinite samples.")
    peak = float(np.max(np.abs(audio)))
    if peak < 1.0e-5:
        raise ValueError("Audio is silent or too quiet to analyze.")

    mono = np.mean(audio, axis=1, dtype=np.float64)
    frame_size = max(1, int(round(sample_rate * 0.020)))
    usable = (len(mono) // frame_size) * frame_size
    frames = mono[:usable].reshape(-1, frame_size)
    frame_rms = np.sqrt(np.mean(frames * frames, axis=1) + 1.0e-20)
    active = frame_rms[frame_rms > max(peak * 1.0e-4, 1.0e-7)]
    if active.size == 0:
        raise ValueError("No usable vocal activity detected.")

    rms = float(np.sqrt(np.mean(mono * mono) + 1.0e-20))
    active_db = _db(float(np.percentile(active, 70)))
    noise_db = _db(float(np.percentile(frame_rms, 10)))
    crest_db = _db(peak) - _db(rms)

    # Estimate high-frequency energy with a stable Butterworth high-pass.
    cutoff = min(5500.0, sample_rate * 0.40)
    if cutoff <= 1000.0:
        high_ratio = 0.0
    else:
        sos = butter(4, cutoff, btype="highpass", fs=sample_rate, output="sos")
        high = sosfilt(sos, mono)
        high_energy = float(np.mean(high * high))
        total_energy = float(np.mean(mono * mono)) + 1.0e-20
        high_ratio = min(1.0, max(0.0, high_energy / total_energy))

    # Conservative heuristics: keep processing moderate and leave final judgement
    # to listening. These values are starting points, not learned model outputs.
    compression = float(np.clip(2.0 + max(0.0, crest_db - 8.0) * 0.22, 1.5, 4.5))
    noise_gap = max(0.0, active_db - noise_db)
    gate = float(np.clip(( -42.0 - noise_db) / 22.0, 0.0, 0.55))
    if noise_gap < 12.0:
        gate = min(gate, 0.15)
    deess = float(np.clip((high_ratio - 0.08) * 3.0, 0.0, 0.65))
    amount = float(np.clip(0.68 + max(0.0, crest_db - 10.0) * 0.012, 0.68, 0.82))

    return {
        "schema_version": 1,
        "engine": "gcreative.reference-match",
        "analysis": {
            "method": "heuristic-wav-v1-not-ai",
            "sample_rate": int(sample_rate),
            "metrics": {
                "duration_seconds": round(len(audio) / sample_rate, 3),
                "channels": int(audio.shape[1]),
                "peak_dbfs": round(_db(peak), 2),
                "rms_dbfs": round(_db(rms), 2),
                "crest_factor_db": round(crest_db, 2),
                "estimated_noise_floor_dbfs": round(noise_db, 2),
                "active_level_dbfs": round(active_db, 2),
                "high_band_energy_ratio": round(high_ratio, 4),
                "input_peak_near_clipping": bool(peak >= 0.98),
            },
        },
        "parameters": {
            "amount": round(amount, 3),
            "target": -18.0,
            "compression": round(compression, 2),
            "gate": round(gate, 3),
            "deess": round(deess, 3),
            "output": 0.0,
        },
    }


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Analyze a vocal WAV and create a conservative G-Creative match JSON preset."
    )
    parser.add_argument("input_wav", type=Path, help="Dry vocal WAV; source is never changed")
    parser.add_argument("--output", type=Path, default=Path("gcreative-auto-match.json"))
    args = parser.parse_args()
    try:
        result = analyze_vocal(args.input_wav)
        args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    except (OSError, RuntimeError, ValueError, sf.SoundFileRuntimeError) as exc:
        print(f"ANALYSIS FAILED: {exc}", file=sys.stderr)
        return 2
    metrics = result["analysis"]["metrics"]
    print(f"Preset written: {args.output}")
    print(f"Duration: {metrics['duration_seconds']} s | Peak: {metrics['peak_dbfs']} dBFS | RMS: {metrics['rms_dbfs']} dBFS")
    if metrics["input_peak_near_clipping"]:
        print("WARNING: input peaks near clipping; repair the recording before processing.")
    print("Method: heuristic signal analysis (not AI). Load this JSON with LOAD MATCH JSON in the VST3.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
