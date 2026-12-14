"""Standard-library checks for the versioned VST3 JSON import contract."""
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SCHEMA = json.loads((ROOT / "reference-match-v1.schema.json").read_text(encoding="utf-8"))
EXAMPLE = json.loads((ROOT / "reference-match-example.json").read_text(encoding="utf-8"))

RANGES = {
    "amount": (0.0, 1.0),
    "target": (-24.0, -12.0),
    "compression": (1.0, 6.0),
    "gate": (0.0, 1.0),
    "deess": (0.0, 1.0),
    "output": (-12.0, 6.0),
}


class MatchJsonContractTests(unittest.TestCase):
    def test_example_has_expected_engine_and_version(self):
        self.assertEqual(EXAMPLE["schema_version"], 1)
        self.assertEqual(EXAMPLE["engine"], "gcreative.reference-match")

    def test_example_has_all_supported_numeric_parameters_in_range(self):
        params = EXAMPLE["parameters"]
        self.assertEqual(set(params), set(RANGES))
        for key, (minimum, maximum) in RANGES.items():
            self.assertIsInstance(params[key], (int, float))
            self.assertGreaterEqual(params[key], minimum)
            self.assertLessEqual(params[key], maximum)

    def test_schema_required_fields_and_parameter_ranges_match_plugin_contract(self):
        self.assertEqual(
            set(SCHEMA["required"]),
            {"schema_version", "engine", "parameters"},
        )
        schema_params = SCHEMA["properties"]["parameters"]["properties"]
        self.assertEqual(set(schema_params), set(RANGES))
        for key, (minimum, maximum) in RANGES.items():
            self.assertEqual(schema_params[key]["minimum"], minimum)
            self.assertEqual(schema_params[key]["maximum"], maximum)

    def test_fixture_is_explicitly_not_ai_output(self):
        self.assertEqual(EXAMPLE["analysis"]["method"], "manual-test-fixture-not-ai")
        self.assertEqual(EXAMPLE["analysis"]["confidence"], 0.0)


if __name__ == "__main__":
    unittest.main()
