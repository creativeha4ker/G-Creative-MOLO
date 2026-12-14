#!/usr/bin/env python3
"""Validate a G-Creative version-1 match JSON file using only Python's stdlib."""
from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
import sys
from typing import Any

ENGINE = "gcreative.reference-match"
MAX_MATCH_FILE_BYTES = 1024 * 1024
PARAMETER_RANGES = {
    "amount": (0.0, 1.0),
    "target": (-24.0, -12.0),
    "compression": (1.0, 6.0),
    "gate": (0.0, 1.0),
    "deess": (0.0, 1.0),
    "output": (-12.0, 6.0),
}
ROOT_KEYS = {"schema_version", "engine", "analysis", "parameters"}


class MatchJsonValidationError(ValueError):
    """Raised when a match JSON document violates the v1 contract."""


def _is_finite_number(value: Any) -> bool:
    # Integers are finite by definition; converting a huge Python int to float
    # can overflow, so only floating-point values need math.isfinite().
    return type(value) is int or (type(value) is float and math.isfinite(value))


def validate_document(document: Any) -> dict[str, Any]:
    if not isinstance(document, dict):
        raise MatchJsonValidationError("Root must be a JSON object.")
    unknown_root = set(document) - ROOT_KEYS
    if unknown_root:
        raise MatchJsonValidationError(
            "Unknown root key(s): " + ", ".join(sorted(unknown_root))
        )
    if type(document.get("schema_version")) is not int or document["schema_version"] != 1:
        raise MatchJsonValidationError("schema_version must be numeric integer 1.")
    if document.get("engine") != ENGINE:
        raise MatchJsonValidationError(f'engine must be "{ENGINE}".')

    analysis = document.get("analysis")
    if analysis is not None:
        if not isinstance(analysis, dict):
            raise MatchJsonValidationError("analysis must be an object when present.")
        if "method" in analysis and not isinstance(analysis["method"], str):
            raise MatchJsonValidationError("analysis.method must be a string.")
        if "sample_rate" in analysis:
            rate = analysis["sample_rate"]
            if type(rate) is not int or rate < 16000:
                raise MatchJsonValidationError("analysis.sample_rate must be an integer >= 16000.")
        if "confidence" in analysis:
            confidence = analysis["confidence"]
            if (not _is_finite_number(confidence) or not 0.0 <= confidence <= 1.0):
                raise MatchJsonValidationError("analysis.confidence must be finite and between 0 and 1.")

    params = document.get("parameters")
    if not isinstance(params, dict):
        raise MatchJsonValidationError("parameters must be an object.")
    missing = set(PARAMETER_RANGES) - set(params)
    extra = set(params) - set(PARAMETER_RANGES)
    if missing:
        raise MatchJsonValidationError("Missing parameter(s): " + ", ".join(sorted(missing)))
    if extra:
        raise MatchJsonValidationError("Unknown parameter(s): " + ", ".join(sorted(extra)))

    for name, (minimum, maximum) in PARAMETER_RANGES.items():
        value = params[name]
        if not _is_finite_number(value):
            raise MatchJsonValidationError(f"{name} must be a finite JSON number.")
        if not minimum <= value <= maximum:
            raise MatchJsonValidationError(
                f"{name} is outside the supported range [{minimum}, {maximum}]."
            )
    return document


def load_document(path: Path) -> dict[str, Any]:
    """Read at most the allowed number of bytes before parsing match JSON."""
    with path.open("rb") as handle:
        raw = handle.read(MAX_MATCH_FILE_BYTES + 1)
    if not raw or len(raw) > MAX_MATCH_FILE_BYTES:
        raise MatchJsonValidationError(
            f"Match JSON file must be between 1 byte and {MAX_MATCH_FILE_BYTES} bytes."
        )
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise MatchJsonValidationError("Match JSON file must use UTF-8 encoding.") from exc
    document = json.loads(text)
    return validate_document(document)


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Validate a G-Creative v1 match JSON file before importing it into the VST3."
    )
    parser.add_argument("match_json", type=Path, help="Path to the match JSON file")
    args = parser.parse_args()
    try:
        load_document(args.match_json)
    except (OSError, UnicodeDecodeError, json.JSONDecodeError, MatchJsonValidationError) as exc:
        print(f"INVALID: {exc}", file=sys.stderr)
        return 2
    print(f"VALID: {args.match_json} matches G-Creative reference-match schema v1.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
