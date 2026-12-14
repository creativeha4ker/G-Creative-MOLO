#!/usr/bin/env python3
"""Inspect DiffVox ITO result tensors without guessing plugin parameter mappings.

This utility is diagnostic only. It never converts DiffVox parameters into
G-Creative's six plugin controls.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

import torch
import yaml


def _load_tensor(path: Path) -> torch.Tensor:
    try:
        value = torch.load(path, map_location="cpu", weights_only=True)
    except TypeError:  # Compatibility with older PyTorch releases.
        value = torch.load(path, map_location="cpu")
    if not isinstance(value, torch.Tensor):
        raise TypeError(f"{path} does not contain a PyTorch tensor")
    return value.detach().cpu()


def inspect_result(result_file: Path, eval_info: Path) -> dict[str, Any]:
    result_dir = result_file.parent
    meta_file = result_dir / "meta.yaml"
    if not meta_file.is_file():
        raise FileNotFoundError(f"Missing metadata file: {meta_file}")
    if not eval_info.is_file():
        raise FileNotFoundError(f"Missing evaluation info file: {eval_info}")

    with meta_file.open("r", encoding="utf-8") as handle:
        meta = yaml.safe_load(handle) or {}
    with eval_info.open("r", encoding="utf-8") as handle:
        info = json.load(handle)

    if not isinstance(meta, dict):
        raise ValueError(f"Expected meta.yaml to contain a mapping: {meta_file}")
    if not isinstance(info, dict):
        raise ValueError(f"Expected evaluation info.json to contain an object: {eval_info}")

    tensor = _load_tensor(result_file)
    finite_mask = torch.isfinite(tensor)
    finite = bool(finite_mask.all().item())
    params_keys = info.get("params_keys", [])
    original_shapes = info.get("params_original_shapes", [])

    if not isinstance(params_keys, list) or not isinstance(original_shapes, list):
        raise ValueError("params_keys and params_original_shapes must both be lists")
    if len(params_keys) != len(original_shapes):
        raise ValueError("params_keys and params_original_shapes have different lengths")

    parameter_layout = []
    for name, shape in zip(params_keys, original_shapes):
        if not isinstance(name, str) or not name:
            raise ValueError("Every params_keys entry must be a non-empty string")
        if not isinstance(shape, (list, tuple)):
            raise ValueError(f"Invalid original shape for parameter {name!r}: {shape!r}")
        if any(not isinstance(dimension, int) or isinstance(dimension, bool) or dimension < 0
               for dimension in shape):
            raise ValueError(f"Invalid dimensions for parameter {name!r}: {shape!r}")
        parameter_layout.append({
            "name": name,
            "original_shape": list(shape) if shape else [1],
        })

    return {
        "result_file": str(result_file.resolve()),
        "metadata_file": str(meta_file.resolve()),
        "tensor_shape": list(tensor.shape),
        "tensor_numel": int(tensor.numel()),
        "tensor_dtype": str(tensor.dtype),
        "tensor_finite": finite,
        "tensor_num_finite": int(torch.isfinite(tensor).sum().item()),
        "parameter_layout": parameter_layout,
        "alignment_shift": meta.get("alignment_shift"),
        "plugin_mapping_status": "not_calibrated",
        "warning": (
            "DiffVox model-space tensor is not the six G-Creative plugin controls. "
            "No conversion or parameter mapping was attempted."
        ),
    }


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Inspect DiffVox pred_param.pth artifacts; no plugin mapping is performed."
    )
    parser.add_argument("result", type=Path, help="pred_param.pth or a directory containing results")
    parser.add_argument(
        "--eval-info",
        type=Path,
        required=True,
        help="The evaluation analysis info.json used by the DiffVox run",
    )
    parser.add_argument("--output", type=Path, help="Optional JSON report path")
    args = parser.parse_args()

    result_files = (
        [args.result] if args.result.is_file()
        else sorted(args.result.rglob("pred_param.pth"))
    )
    if not result_files:
        parser.error(f"No pred_param.pth files found under: {args.result}")

    reports = [inspect_result(path, args.eval_info) for path in result_files]
    document = {"schema": "gcreative.diffvox-inspection.v1", "results": reports}
    rendered = json.dumps(document, indent=2, ensure_ascii=False, allow_nan=False)

    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(rendered + "\n", encoding="utf-8")
    print(rendered)
    if any(not report["tensor_finite"] for report in reports):
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
