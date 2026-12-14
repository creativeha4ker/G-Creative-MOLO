"""Tests for the offline heuristic vocal analyzer."""
from pathlib import Path
import tempfile
import unittest

import numpy as np
import soundfile as sf

from analyze_vocal import analyze_vocal
from validate_match_json import validate_document


class VocalAnalyzerTests(unittest.TestCase):
    def _write_tone(self, path: Path, sample_rate: int = 44100):
        duration = 3.0
        t = np.arange(int(sample_rate * duration), dtype=np.float32) / sample_rate
        signal = 0.12 * np.sin(2 * np.pi * 220 * t) + 0.025 * np.sin(2 * np.pi * 7200 * t)
        signal[::997] += 0.01
        sf.write(path, signal, sample_rate, subtype="PCM_16")

    def test_analyzer_emits_valid_v1_preset(self):
        with tempfile.TemporaryDirectory() as directory:
            wav = Path(directory) / "vocal.wav"
            self._write_tone(wav)
            document = analyze_vocal(wav)
            validate_document(document)
            self.assertEqual(document["analysis"]["method"], "heuristic-wav-v1-not-ai")
            self.assertEqual(document["analysis"]["sample_rate"], 44100)
            self.assertEqual(set(document["parameters"]), {
                "amount", "target", "compression", "gate", "deess", "output"
            })

    def test_analyzer_rejects_silent_audio(self):
        with tempfile.TemporaryDirectory() as directory:
            wav = Path(directory) / "silence.wav"
            sf.write(wav, np.zeros(44100 * 2, dtype=np.float32), 44100)
            with self.assertRaisesRegex(ValueError, "silent"):
                analyze_vocal(wav)

    def test_analyzer_rejects_short_audio(self):
        with tempfile.TemporaryDirectory() as directory:
            wav = Path(directory) / "short.wav"
            sf.write(wav, np.ones(8000, dtype=np.float32) * 0.1, 16000)
            with self.assertRaisesRegex(ValueError, "2 seconds"):
                analyze_vocal(wav)

    def test_analyzer_reports_clipping_risk(self):
        with tempfile.TemporaryDirectory() as directory:
            wav = Path(directory) / "hot.wav"
            signal = np.ones(44100 * 2, dtype=np.float32) * 0.995
            sf.write(wav, signal, 44100, subtype="FLOAT")
            result = analyze_vocal(wav)
            self.assertTrue(result["analysis"]["metrics"]["input_peak_near_clipping"])


if __name__ == "__main__":
    unittest.main()
