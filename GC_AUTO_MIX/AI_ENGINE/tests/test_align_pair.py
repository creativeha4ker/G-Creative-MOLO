"""Synthetic regression tests for the CPU WAV alignment utility."""
from __future__ import annotations

import contextlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import numpy as np
import soundfile as sf

HERE = Path(__file__).resolve().parent
ENGINE = HERE.parent
sys.path.insert(0, str(ENGINE))

import align_pair  # noqa: E402


class AlignmentTests(unittest.TestCase):
    def test_cli_rejects_non_finite_or_out_of_range_thresholds(self):
        invalid_cases = [
            ("--min-confidence", "-0.1", "--max-lag-seconds", "1.0"),
            ("--min-confidence", "1.1", "--max-lag-seconds", "1.0"),
            ("--min-confidence", "nan", "--max-lag-seconds", "1.0"),
            ("--min-confidence", "0.1", "--max-lag-seconds", "inf"),
        ]
        for confidence_flag, confidence, lag_flag, lag in invalid_cases:
            with self.subTest(confidence=confidence, lag=lag):
                argv = [
                    "align_pair.py", "missing-dry.wav", "missing-reference.wav",
                    confidence_flag, confidence, lag_flag, lag,
                ]
                captured = io.StringIO()
                with patch.object(sys, "argv", argv), contextlib.redirect_stdout(captured):
                    result = align_pair.main()
                self.assertEqual(result, 2)
                report = json.loads(captured.getvalue())
                self.assertFalse(report["ok"])
                self.assertIn("finite", report["error"])

    def test_positive_lag_means_reference_starts_later(self):
        rng = np.random.default_rng(2026)
        dry = rng.normal(size=300)
        wet = np.concatenate([np.zeros(18), dry[:-18]])
        lag, score = align_pair.estimate_lag(dry, wet, max_lag_seconds=1.0)
        self.assertEqual(lag, 18)
        self.assertGreater(score, 0.99)

    def test_cli_writes_common_44100_hz_pair(self):
        sr = 44100
        seconds = 5.0
        hop = int(sr * 0.020)
        rng = np.random.default_rng(91)
        # Non-periodic block levels avoid false correlation peaks from a repeating envelope.
        levels = rng.uniform(0.12, 0.9, size=int(seconds * sr / hop)).astype(np.float32)
        mod = np.repeat(levels, hop)
        t = np.arange(len(mod), dtype=np.float32) / sr
        dry = (mod * np.sin(2 * np.pi * 220 * t)).astype(np.float32)
        delay = 20 * hop
        wet = np.concatenate([np.zeros(delay, dtype=np.float32), dry])
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            dry_path, wet_path = root / "dry.wav", root / "wet.wav"
            sf.write(dry_path, dry, sr)
            sf.write(wet_path, wet, sr)
            output = root / "aligned"
            argv = [
                "align_pair.py", str(dry_path), str(wet_path),
                "--output-dir", str(output), "--max-lag-seconds", "1.0",
            ]
            captured = io.StringIO()
            with patch.object(sys, "argv", argv), contextlib.redirect_stdout(captured):
                result = align_pair.main()
            self.assertEqual(result, 0)
            report = json.loads(captured.getvalue())
            self.assertEqual(report["lag_blocks"], 20)
            self.assertGreater(report["confidence"], 0.12)
            dry_out = output / "dry_aligned_44100.wav"
            wet_out = output / "reference_aligned_44100.wav"
            self.assertTrue(dry_out.is_file())
            self.assertTrue(wet_out.is_file())
            a, sr_a = sf.read(dry_out)
            b, sr_b = sf.read(wet_out)
            self.assertEqual(sr_a, 44100)
            self.assertEqual(sr_b, 44100)
            self.assertEqual(len(a), len(b))
            self.assertGreater(len(a), sr * 2)


if __name__ == "__main__":
    unittest.main()
