"""Standard-library checks for the versioned VST3 JSON import contract."""
import json
from pathlib import Path
import tempfile
import unittest

from validate_match_json import (
    MAX_MATCH_FILE_BYTES,
    MatchJsonValidationError,
    load_document,
    validate_document,
)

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

    def test_validator_accepts_manual_fixture(self):
        self.assertIs(validate_document(EXAMPLE), EXAMPLE)

    def test_file_loader_accepts_valid_fixture(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "match.json"
            path.write_text(json.dumps(EXAMPLE), encoding="utf-8")
            self.assertEqual(load_document(path), EXAMPLE)

    def test_file_loader_rejects_empty_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "empty.json"
            path.write_bytes(b"")
            with self.assertRaises(MatchJsonValidationError):
                load_document(path)

    def test_file_loader_rejects_invalid_utf8(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "invalid-encoding.json"
            path.write_bytes(bytes([0xFF, 0xFE]))
            with self.assertRaises(MatchJsonValidationError):
                load_document(path)

    def test_file_loader_rejects_file_over_one_mib_before_json_parse(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "large.json"
            path.write_bytes(b" " * (MAX_MATCH_FILE_BYTES + 1))
            with self.assertRaises(MatchJsonValidationError):
                load_document(path)

    def test_validator_rejects_string_version(self):
        document = dict(EXAMPLE, schema_version="1")
        with self.assertRaises(MatchJsonValidationError):
            validate_document(document)

    def test_validator_rejects_boolean_parameter(self):
        document = json.loads(json.dumps(EXAMPLE))
        document["parameters"]["amount"] = True
        with self.assertRaises(MatchJsonValidationError):
            validate_document(document)

    def test_validator_rejects_out_of_range_parameter(self):
        document = json.loads(json.dumps(EXAMPLE))
        document["parameters"]["output"] = 99
        with self.assertRaises(MatchJsonValidationError):
            validate_document(document)

    def test_validator_rejects_oversized_integer_without_crashing(self):
        document = json.loads(json.dumps(EXAMPLE))
        document["parameters"]["output"] = 10 ** 10000
        with self.assertRaises(MatchJsonValidationError):
            validate_document(document)

    def test_validator_rejects_unknown_parameter(self):
        document = json.loads(json.dumps(EXAMPLE))
        document["parameters"]["made_up"] = 0.5
        with self.assertRaises(MatchJsonValidationError):
            validate_document(document)

    def test_validator_rejects_unknown_root_key(self):
        document = dict(EXAMPLE, extra="not allowed")
        with self.assertRaises(MatchJsonValidationError):
            validate_document(document)

    def test_validator_rejects_non_object_analysis(self):
        document = dict(EXAMPLE, analysis="not-an-object")
        with self.assertRaises(MatchJsonValidationError):
            validate_document(document)

    def test_validator_rejects_low_analysis_sample_rate(self):
        document = json.loads(json.dumps(EXAMPLE))
        document["analysis"]["sample_rate"] = 8000
        with self.assertRaises(MatchJsonValidationError):
            validate_document(document)

    def test_validator_rejects_boolean_analysis_confidence(self):
        document = json.loads(json.dumps(EXAMPLE))
        document["analysis"]["confidence"] = True
        with self.assertRaises(MatchJsonValidationError):
            validate_document(document)

    def test_fixture_is_explicitly_not_ai_output(self):
        self.assertEqual(EXAMPLE["analysis"]["method"], "manual-test-fixture-not-ai")
        self.assertEqual(EXAMPLE["analysis"]["confidence"], 0.0)


if __name__ == "__main__":
    unittest.main()
