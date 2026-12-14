"""Static cross-checks for the JUCE VST3 match-JSON importer contract."""
from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[2] / "Source" / "PluginProcessor.cpp"


class Vst3ImportContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8")

    def test_all_six_schema_parameter_ids_are_imported(self):
        for parameter in ("amount", "target", "compression", "gate", "deess", "output"):
            with self.subTest(parameter=parameter):
                self.assertIn(f'"{parameter}"', self.source)

    def test_schema_version_is_compared_without_narrowing(self):
        self.assertIn("static_cast<juce::int64>(schemaVersion) != 1", self.source)

    def test_unknown_root_keys_are_rejected(self):
        self.assertIn("Unknown top-level match JSON key:", self.source)

    def test_match_json_import_has_a_file_size_limit_before_parsing(self):
        self.assertIn("maxMatchFileBytes = 1024 * 1024", self.source)
        self.assertLess(
            self.source.index("file.getSize() > maxMatchFileBytes"),
            self.source.index("juce::JSON::parse(file)"),
        )

    def test_out_of_range_values_are_rejected_not_clamped(self):
        self.assertIn("Out-of-range parameter value:", self.source)
        self.assertIn("numericValue < static_cast<double>(range.start)", self.source)
        self.assertIn("numericValue > static_cast<double>(range.end)", self.source)

    def test_optional_analysis_metadata_is_validated(self):
        self.assertIn("analysis.sample_rate", self.source)
        self.assertIn("analysis.confidence", self.source)
        self.assertIn("analysis.method", self.source)

    def test_all_parameters_are_validated_before_host_updates(self):
        self.assertIn("Validate every value before changing any host parameter.", self.source)
        self.assertIn("for (const auto& item : pending)", self.source)
        self.assertIn("item.parameter->setValueNotifyingHost(item.normalised)", self.source)


if __name__ == "__main__":
    unittest.main()
