"""Unit tests for module-level exports, solve(), and all exposed enums."""

from __future__ import annotations

import printemps


class TestModuleExports:
    def test_version(self):
        assert isinstance(printemps.__version__, str)
        assert len(printemps.__version__) > 0

    def test_public_exports_and_namespace(self):
        for name in printemps.__all__:
            assert hasattr(printemps, name), f"Missing exported symbol: {name}"
        public_names = [n for n in dir(printemps) if not n.startswith("_")]
        assert "PackageNotFoundError" not in public_names
        assert "annotations" not in public_names

    def test_all_alias(self):
        assert printemps.ALL == printemps.Range.All

    def test_solve(self):
        model = printemps.IPModel("module_solve")
        x = model.create_variables("x", 2, 0, 1)
        model.create_constraint("c", x(0) + x(1) >= 1)
        model.minimize(2 * x(0) + 3 * x(1))

        res_default = printemps.solve(model)
        assert res_default.solution.is_feasible()
        assert res_default.solution.objective() == 2.0

        model2 = printemps.IPModel("module_solve_opt")
        y = model2.create_variables("y", 2, 0, 1)
        model2.create_constraint("c", y(0) + y(1) >= 1)
        model2.minimize(2 * y(0) + 3 * y(1))

        opt = printemps.Option()
        opt.output.verbose = printemps.Verbose.Off
        res_opt = printemps.solve(model2, opt)
        assert res_opt.solution.is_feasible()
        assert res_opt.solution.objective() == 2.0


class TestEnums:
    def test_range(self):
        assert list(printemps.Range.__members__.keys()) == ["All"]

    def test_verbose(self):
        assert list(printemps.Verbose.__members__.keys()) == [
            "Off",
            "Warning",
            "Minimal",
            "Outer",
            "Inner",
            "Full",
            "Debug",
        ]

    def test_tabu_mode(self):
        assert list(printemps.TabuMode.__members__.keys()) == ["All", "Any"]

    def test_selection_mode(self):
        assert list(printemps.SelectionMode.__members__.keys()) == [
            "Off",
            "Defined",
            "Smaller",
            "Larger",
            "Independent",
            "UserDefined",
        ]

    def test_algorithm_type(self):
        assert list(printemps.AlgorithmType.__members__.keys()) == [
            "PDLP",
            "CDCL",
            "LagrangeDual",
            "LocalSearch",
            "TabuSearch",
        ]

    def test_tabu_search_restart_mode(self):
        assert list(printemps.TabuSearchRestartMode.__members__.keys()) == [
            "Simple",
            "Smart",
        ]

    def test_chain_move_reduce_mode(self):
        assert list(printemps.ChainMoveReduceMode.__members__.keys()) == [
            "OverlapRate",
            "Shuffle",
        ]

    def test_improvability_screening_mode(self):
        assert list(
            printemps.ImprovabilityScreeningMode.__members__.keys()
        ) == [
            "Off",
            "Soft",
            "Aggressive",
            "Intensive",
            "Automatic",
        ]

    def test_pdlp_target(self):
        assert list(printemps.PDLPTarget.__members__.keys()) == [
            "Binary",
            "All",
        ]

    def test_cdcl_restart_mode(self):
        assert list(printemps.CDCLRestartMode.__members__.keys()) == [
            "Geometric",
            "Luby",
            "Adaptive",
        ]

    def test_sort_mode(self):
        assert list(printemps.SortMode.__members__.keys()) == [
            "Off",
            "Ascending",
            "Descending",
        ]

    def test_termination_status(self):
        assert list(printemps.TerminationStatus.__members__.keys()) == [
            "UNKNOWN",
            "OPTIMAL",
            "FEASIBLE",
            "INFEASIBLE",
            "TIME_OVER",
            "ITERATION_OVER",
            "INTERRUPTION",
            "REACH_TARGET",
        ]
