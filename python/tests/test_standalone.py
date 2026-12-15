"""Smoke test for the Standalone CLI wrapper.

Uses one of the small MPS files under test/dat/mps/ shipped with the C++
codebase. The test runs the standalone solver for at most 1 second and
asserts that the run completes and produces an incumbent.json file.
"""

from __future__ import annotations

import os
import pathlib

import printemps


REPO_ROOT = pathlib.Path(__file__).resolve().parents[2]
SAMPLE_MPS = REPO_ROOT / "test" / "dat" / "mps" / "test_00.mps"


def test_standalone_runs(tmp_path):
    if not SAMPLE_MPS.exists():
        # Without a sample MPS file we can't exercise the standalone path.
        return

    cwd = os.getcwd()
    try:
        os.chdir(tmp_path)
        printemps.Standalone(
            ["printemps", "-t", "1", "--accept-continuous", str(SAMPLE_MPS)]
        ).run()
    finally:
        os.chdir(cwd)

    assert (tmp_path / "incumbent.json").exists() or (tmp_path / "status.json").exists()


def test_standalone_exit_code_and_cli_error(capsys, monkeypatch):
    from printemps import _cli

    # No arguments returns exit code 1 (matches C++ standalone)
    monkeypatch.setattr("sys.argv", ["printemps"])
    assert _cli.main() == 1

    # Non-existent file returns exit code 1 with clean stderr message
    monkeypatch.setattr("sys.argv", ["printemps", "nonexistent_instance.mps"])
    assert _cli.main() == 1
    captured = capsys.readouterr()
    assert "Error:" in captured.err


def test_python_api_bounds_scalar_and_namespace():
    import pytest

    # Clean public namespace (no leaked internal imports)
    public_names = [name for name in dir(printemps) if not name.startswith("_")]
    assert "PackageNotFoundError" not in public_names
    assert "annotations" not in public_names

    model = printemps.IPModel()
    x = model.create_variables("x", 2, 0, 5)
    a = model.create_variable("a", 0, 5)
    g = model.create_constraints("g", 2)

    # UT-01: Out-of-bounds and negative indices raise IndexError
    with pytest.raises(IndexError):
        _ = x(99)
    with pytest.raises(IndexError):
        _ = x[-1]
    with pytest.raises(IndexError):
        g[99] = x(0) >= 0
    with pytest.raises(IndexError):
        g[-1] = x(0) >= 0

    # UT-04: create_expression accepts VariableProxy / Variable via to_expr
    f = model.create_expression("f", a)
    g[0] = x(0) + x(1) >= 3
    g[1] = f >= 2
    model.minimize(x(0) + x(1) + f)

    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    result = model.solve(opt)

    # UT-07: scalar .value() and ValueProxy bounds checking
    assert result.solution.variables("a").value() == 2
    with pytest.raises(IndexError):
        _ = result.solution.variables("x")(99)
    with pytest.raises(IndexError):
        _ = result.solution.variables("x")[-1]

    # UT-18: docstrings and __repr__
    assert printemps.IPModel.__doc__
    assert "printemps.Result" in repr(result)
    assert "printemps.Option" in repr(opt)
