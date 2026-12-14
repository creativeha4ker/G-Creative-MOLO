"""Static safety checks for the locally maintained DiffVox CPU ITO port."""
from __future__ import annotations

import ast
from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / "diffvox_cpu" / "ito_cpu.py"


class DiffVoxCpuPortTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8")
        cls.tree = ast.parse(cls.source, filename=str(SOURCE))

    def test_source_is_valid_python(self):
        compile(self.source, str(SOURCE), "exec")

    def test_no_tensor_cuda_method_calls_remain(self):
        calls = []
        for node in ast.walk(self.tree):
            if isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute):
                if node.func.attr == "cuda":
                    calls.append(node.lineno)
        self.assertEqual(calls, [], f"CUDA method calls remain at lines: {calls}")

    def test_cpu_is_default_and_thread_count_is_bounded_by_cli(self):
        self.assertIn('choices=["cpu", "cuda"], default="cpu"', self.source)
        self.assertIn('"--cpu-threads", type=int, default=2', self.source)
        self.assertIn("torch.set_num_threads(args.cpu_threads)", self.source)

    def test_checkpoint_stats_are_loaded_with_device_mapping(self):
        self.assertIn('torch.load(train_root / "param_stats.pt", map_location=device)', self.source)
        self.assertIn('torch.load(ckpt_dir / "param_stats.pt", map_location=device)', self.source)

    def test_both_optimisation_paths_use_safe_peak_normalisation(self):
        self.assertEqual(self.source.count("safe_peak_scaler(ref_audio)"), 2)

    def test_embedding_arccos_inputs_are_clamped(self):
        self.assertNotIn("torch.arccos(mid_embs_pred @ ref_mid_embs.T)", self.source)
        self.assertNotIn("torch.arccos(side_embs_pred @ ref_side_embs.T)", self.source)
        self.assertIn(".clamp(-1.0 + 1e-6, 1.0 - 1e-6)", self.source)

    def test_silent_reference_is_rejected_before_peak_normalisation(self):
        self.assertIn('Reference audio is silent or invalid', self.source)


if __name__ == "__main__":
    unittest.main()
