"""Unit tests for printemps.Standalone and printemps._cli."""

from __future__ import annotations

import os
import pathlib

import printemps
from printemps import _cli


REPO_ROOT = pathlib.Path(__file__).resolve().parents[2]
SAMPLE_MPS = REPO_ROOT / "test" / "dat" / "mps" / "test_00.mps"


class TestStandalone:
    def test_run(self, tmp_path: pathlib.Path):
        if not SAMPLE_MPS.exists():
            return

        cwd = os.getcwd()
        try:
            os.chdir(tmp_path)
            ret = printemps.Standalone(
                ["printemps", "-t", "1", "--accept-continuous", str(SAMPLE_MPS)]
            ).run()
        finally:
            os.chdir(cwd)

        assert ret == 0
        assert (tmp_path / "incumbent.json").exists() or (
            tmp_path / "status.json"
        ).exists()

    def test_run_no_args(self):
        ret = printemps.Standalone(["printemps"]).run()
        assert ret == 1


class TestCLI:
    def test_main_no_args(self, monkeypatch):
        monkeypatch.setattr("sys.argv", ["printemps"])
        assert _cli.main() == 1

    def test_main_nonexistent_file(self, capsys, monkeypatch):
        monkeypatch.setattr("sys.argv", ["printemps", "nonexistent_instance.mps"])
        assert _cli.main() == 1
        captured = capsys.readouterr()
        assert "Error:" in captured.err
