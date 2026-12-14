#!/usr/bin/env python3
"""Preflight validator for G-CREATIVE AUTO MIX reference-match WAV inputs.

This checks the two-file workflow before the DiffVox CPU adapter is invoked.
It does not perform AI inference or generate effect settings.
Uses only the Python standard library; WAV files must be uncompressed PCM.
"""
from __future__ import annotations

import argparse
import json
import math
import wave
from pathlib import Path


def inspect_wav(path: Path) -> dict:
    if not path.is_file():
        raise ValueError(f"File not found: {path}")
    try:
        with wave.open(str(path), "rb") as wav:
            channels = wav.getnchannels()
            sample_rate = wav.getframerate()
            frames = wav.getnframes()
            sample_width = wav.getsampwidth()
            compression = wav.getcomptype()
    except (wave.Error, EOFError) as exc:
        raise ValueError(f"Cannot read PCM WAV {path}: {exc}") from exc

    duration = frames / sample_rate if sample_rate else 0.0
    if compression != "NONE":
        raise ValueError(f"{path.name}: WAV must be uncompressed PCM")
    if channels not in (1, 2):
        raise ValueError(f"{path.name}: expected mono or stereo, got {channels} channels")
    if sample_rate < 16000:
        raise ValueError(f"{path.name}: sample rate is too low ({sample_rate} Hz)")
    if sample_width not in (2, 3, 4):
        raise ValueError(f"{path.name}: expected 16-, 24-, or 32-bit PCM")
    if duration < 2.0:
        raise ValueError(f"{path.name}: audio is too short ({duration:.2f}s); minimum is 2s")
    if frames == 0:
        raise ValueError(f"{path.name}: audio contains no frames")

    return {
        "path": str(path.resolve()),
        "channels": channels,
        "sample_rate": sample_rate,
        "frames": frames,
        "sample_width_bytes": sample_width,
        "duration_seconds": round(duration, 3),
    }


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Validate dry target vocal and processed reference vocal WAV files."
    )
    parser.add_argument("dry_target", type=Path, help="Dry/unprocessed target vocal WAV")
    parser.add_argument("processed_reference", type=Path, help="Processed reference vocal WAV")
    parser.add_argument("--json", action="store_true", help="Print machine-readable JSON")
    args = parser.parse_args()

    try:
        dry = inspect_wav(args.dry_target)
        reference = inspect_wav(args.processed_reference)
        # Different rates and leading/trailing silence are valid before alignment.
        # Report them as advisories; align_pair.py performs resampling and overlap trimming.
        advisories = []
        if dry["sample_rate"] != reference["sample_rate"]:
            advisories.append("Sample rates differ; align_pair.py will resample both to 44.1 kHz.")
        duration_delta = abs(dry["duration_seconds"] - reference["duration_seconds"])
        if duration_delta > 0.25:
            advisories.append(
                f"Durations differ by {duration_delta:.3f}s; confirm the files are the same take "
                "and inspect the common region after alignment."
            )

        report = {
            "ok": True,
            "stage": "input_preflight_only",
            "device": "cpu",
            "advisories": advisories,
            "dry_target": dry,
            "processed_reference": reference,
            "notice": (
                "Inputs passed basic WAV checks. This is not an AI match result; "
                "DiffVox analysis assets, CPU port, and alignment adapter are still required."
            ),
        }
        print(json.dumps(report, indent=2) if args.json else
              "PASS: both WAV files passed basic checks. Review advisories if shown; AI analysis has not been run.")
        return 0
    except ValueError as exc:
        report = {"ok": False, "stage": "input_preflight_only", "error": str(exc)}
        print(json.dumps(report, indent=2) if args.json else f"FAIL: {exc}")
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
