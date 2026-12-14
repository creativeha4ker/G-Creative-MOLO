#!/usr/bin/env python3
"""CPU waveform alignment for a dry vocal and its processed version.

IMPORTANT: use only when both files are the same performance/take.
This estimates a coarse offset from 20 ms RMS envelopes, trims to common
content, resamples to 44.1 kHz, and writes aligned PCM WAV files.
It is not source separation, time-stretching, or AI reference matching.
"""
from __future__ import annotations

import argparse
import json
import math
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

TARGET_SR = 44100
ENVELOPE_HOP_MS = 20


def load_audio(path: Path) -> tuple[np.ndarray, int]:
    if not path.is_file():
        raise ValueError(f"File not found: {path}")
    audio, sr = sf.read(str(path), dtype="float32", always_2d=True)
    if audio.size == 0 or sr <= 0:
        raise ValueError(f"Empty or invalid audio file: {path}")
    if not np.isfinite(audio).all():
        raise ValueError(f"Audio contains NaN or infinite samples: {path}")
    if audio.shape[0] < sr * 2:
        raise ValueError(f"{path.name}: audio must be at least 2 seconds")
    if sr != TARGET_SR:
        from math import gcd
        g = gcd(TARGET_SR, sr)
        audio = resample_poly(audio, TARGET_SR // g, sr // g, axis=0).astype(np.float32)
        sr = TARGET_SR
    return audio, sr


def rms_envelope(audio: np.ndarray, sr: int) -> np.ndarray:
    mono = audio.mean(axis=1)
    hop = max(1, int(sr * ENVELOPE_HOP_MS / 1000))
    usable = (len(mono) // hop) * hop
    if usable < hop * 10:
        raise ValueError("Not enough audio for alignment analysis")
    blocks = mono[:usable].reshape(-1, hop)
    env = np.sqrt(np.mean(blocks * blocks, axis=1) + 1e-12)
    env = np.log(env + 1e-6)
    env -= env.mean()
    std = env.std()
    if std < 1e-5:
        raise ValueError("Audio is too quiet or has no useful level variation")
    return env / std


def estimate_lag(dry_env: np.ndarray, wet_env: np.ndarray, max_lag_seconds: float) -> tuple[int, float]:
    max_lag = int(max_lag_seconds * 1000 / ENVELOPE_HOP_MS)
    best_lag = 0
    best_score = -1.0
    min_overlap = max(25, int(min(len(dry_env), len(wet_env)) * 0.60))

    # Positive lag means the wet/reference file starts later than the dry file.
    for lag in range(-max_lag, max_lag + 1):
        dry_start = max(0, -lag)
        wet_start = max(0, lag)
        count = min(len(dry_env) - dry_start, len(wet_env) - wet_start)
        if count < min_overlap:
            continue
        a = dry_env[dry_start:dry_start + count]
        b = wet_env[wet_start:wet_start + count]
        denom = float(np.linalg.norm(a) * np.linalg.norm(b))
        if denom < 1e-10:
            continue
        score = float(np.dot(a, b) / denom)
        if score > best_score:
            best_score, best_lag = score, lag

    if best_score < 0:
        raise ValueError("Could not find a valid overlapping region")
    return best_lag, best_score


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Align two WAV files from the SAME vocal performance/take."
    )
    parser.add_argument("dry_target", type=Path)
    parser.add_argument("processed_reference", type=Path)
    parser.add_argument("--output-dir", type=Path, default=Path("aligned"))
    parser.add_argument("--max-lag-seconds", type=float, default=5.0)
    parser.add_argument("--min-confidence", type=float, default=0.12)
    parser.add_argument("--force-low-confidence", action="store_true")
    args = parser.parse_args()

    try:
        if not math.isfinite(args.max_lag_seconds) or not 0 < args.max_lag_seconds <= 30:
            raise ValueError("--max-lag-seconds must be finite, > 0, and <= 30")
        if not math.isfinite(args.min_confidence) or not 0 <= args.min_confidence <= 1:
            raise ValueError("--min-confidence must be finite and between 0 and 1")
        dry, sr = load_audio(args.dry_target)
        wet, wet_sr = load_audio(args.processed_reference)
        if sr != wet_sr:
            raise ValueError("Internal sample-rate mismatch after resampling")

        dry_env = rms_envelope(dry, sr)
        wet_env = rms_envelope(wet, sr)
        lag_blocks, confidence = estimate_lag(dry_env, wet_env, args.max_lag_seconds)
        lag_samples = lag_blocks * int(sr * ENVELOPE_HOP_MS / 1000)

        if confidence < args.min_confidence and not args.force_low_confidence:
            raise ValueError(
                f"Alignment confidence {confidence:.3f} is below "
                f"{args.min_confidence:.3f}. Confirm both files are the same take; "
                "if correct, retry with --force-low-confidence."
            )

        if lag_samples > 0:
            dry_start, wet_start = 0, lag_samples
        else:
            dry_start, wet_start = -lag_samples, 0
        common = min(len(dry) - dry_start, len(wet) - wet_start)
        if common < sr * 2:
            raise ValueError("Less than 2 seconds of common audio remains after alignment")

        dry_aligned = dry[dry_start:dry_start + common]
        wet_aligned = wet[wet_start:wet_start + common]
        args.output_dir.mkdir(parents=True, exist_ok=True)
        dry_out = args.output_dir / "dry_aligned_44100.wav"
        wet_out = args.output_dir / "reference_aligned_44100.wav"
        sf.write(str(dry_out), dry_aligned, sr, subtype="PCM_24")
        sf.write(str(wet_out), wet_aligned, sr, subtype="PCM_24")

        report = {
            "ok": True,
            "stage": "waveform_alignment",
            "device": "cpu",
            "sample_rate": sr,
            "lag_blocks": lag_blocks,
            "lag_seconds": round(lag_samples / sr, 4),
            "confidence": round(confidence, 4),
            "common_duration_seconds": round(common / sr, 3),
            "dry_output": str(dry_out.resolve()),
            "reference_output": str(wet_out.resolve()),
            "warning": (
                "Alignment is meaningful only when both files contain the same "
                "performance. No time stretching or AI inference was performed."
            ),
        }
        print(json.dumps(report, indent=2))
        return 0
    except (ValueError, RuntimeError, OSError) as exc:
        print(json.dumps({
            "ok": False,
            "stage": "waveform_alignment",
            "error": str(exc),
        }, indent=2))
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
