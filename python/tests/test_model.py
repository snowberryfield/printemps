"""Unit tests for printemps.IPModel (one test method per exposed method)."""

from __future__ import annotations

from pathlib import Path

import pytest

import printemps


def _quiet_option() -> printemps.Option:
    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    return opt


class TestIPModel:
    def test_init(self):
        m_default = printemps.IPModel()
        assert m_default.name() == ""
        assert m_default.is_solved() is False
        assert printemps.IPModel.__doc__

        m_named = printemps.IPModel("my_model")
        assert m_named.name() == "my_model"

    def test_name(self):
        m = printemps.IPModel("sample_name")
        assert m.name() == "sample_name"

    def test_set_name(self):
        m = printemps.IPModel()
        m.set_name("renamed")
        assert m.name() == "renamed"

    def test_is_solved(self):
        m = printemps.IPModel()
        x = m.create_variables("x", 2, 0, 1)
        m.create_constraint("c", x(0) + x(1) >= 1)
        m.minimize(x(0) + 2 * x(1))
        assert m.is_solved() is False
        m.solve(_quiet_option())
        assert m.is_solved() is True

    def test_is_minimization(self):
        m_min = printemps.IPModel()
        x = m_min.create_variable("x", 0, 1)
        m_min.minimize(x)
        assert m_min.is_minimization() is True

        m_max = printemps.IPModel()
        y = m_max.create_variable("y", 0, 1)
        m_max.maximize(y)
        assert m_max.is_minimization() is False

    def test_is_defined_objective(self):
        m = printemps.IPModel()
        x = m.create_variable("x", 0, 1)
        assert m.is_defined_objective() is False
        m.minimize(x)
        assert m.is_defined_objective() is True

    def test_read_mps(self, tmp_path: Path):
        mps_int = tmp_path / "int_sample.mps"
        mps_int.write_text(
            "NAME          INT_SAMPLE\n"
            "ROWS\n"
            " N  OBJ\n"
            " G  C0\n"
            "COLUMNS\n"
            "    INTORG    'MARKER'                 'INTORG'\n"
            "    X0        OBJ       2.0\n"
            "    X0        C0        1.0\n"
            "    X1        OBJ       3.0\n"
            "    X1        C0        1.0\n"
            "    INTEND    'MARKER'                 'INTEND'\n"
            "RHS\n"
            "    RHS       C0        1.0\n"
            "BOUNDS\n"
            " BV BND       X0\n"
            " BV BND       X1\n"
            "ENDATA\n"
        )
        m = printemps.IPModel()
        m.read_mps(str(mps_int))
        res = m.solve(_quiet_option())
        assert res.solution.is_feasible() is True
        assert res.solution.objective() == 2.0

        mps_cont = tmp_path / "cont_sample.mps"
        mps_cont.write_text(
            "NAME          CONT_SAMPLE\n"
            "ROWS\n"
            " N  OBJ\n"
            " G  C0\n"
            "COLUMNS\n"
            "    X0        OBJ       2.0\n"
            "    X0        C0        1.0\n"
            "RHS\n"
            "    RHS       C0        1.0\n"
            "BOUNDS\n"
            " UP BND       X0        5.0\n"
            "ENDATA\n"
        )
        m_cont = printemps.IPModel()
        m_cont.read_mps(str(mps_cont), accept_continuous=True)
        res_cont = m_cont.solve(_quiet_option())
        assert res_cont.solution.is_feasible() is True
        assert res_cont.solution.objective() == 2.0

    def test_read_lp(self, tmp_path: Path):
        lp_path = tmp_path / "sample.lp"
        lp_path.write_text(
            "Minimize\n"
            " obj: 2 x0 + 3 x1\n"
            "Subject To\n"
            " c0: x0 + x1 >= 1\n"
            "Binary\n"
            " x0 x1\n"
            "End\n"
        )
        m = printemps.IPModel()
        m.read_lp(str(lp_path))
        assert m.name() == "sample"
        res = m.solve(_quiet_option())
        assert res.solution.is_feasible() is True
        assert res.solution.objective() == 2.0

        lp_cont = tmp_path / "cont.lp"
        lp_cont.write_text(
            "Minimize\n"
            " obj: 2 x0\n"
            "Subject To\n"
            " c0: x0 >= 1\n"
            "Bounds\n"
            " 0 <= x0 <= 5\n"
            "End\n"
        )
        m_cont = printemps.IPModel()
        m_cont.read_lp(str(lp_cont), accept_continuous=True)
        res_cont = m_cont.solve(_quiet_option())
        assert res_cont.solution.is_feasible() is True
        assert res_cont.solution.objective() == 2.0

    def test_read_opb(self, tmp_path: Path):
        opb_path = tmp_path / "sample.opb"
        opb_path.write_text(
            "* #variable= 2 #constraint= 1\n"
            "min: +2 x1 +3 x2 ;\n"
            "+1 x1 +1 x2 >= 1 ;\n"
        )
        m = printemps.IPModel()
        m.read_opb(str(opb_path))
        res = m.solve(_quiet_option())
        assert res.solution.is_feasible() is True
        assert res.solution.objective() == 2.0

    def test_read_wcnf(self, tmp_path: Path):
        wcnf_path = tmp_path / "sample.wcnf"
        wcnf_path.write_text("h 1 2 0\n2 -1 0\n3 -2 0\n")
        m = printemps.IPModel()
        m.read_wcnf(str(wcnf_path))
        res = m.solve(_quiet_option())
        assert res.solution.is_feasible() is True
        assert res.solution.objective() == 2.0

    def test_read_file(self, tmp_path: Path):
        lp_path = tmp_path / "auto.lp"
        lp_path.write_text(
            "Minimize\n"
            " obj: 2 x0 + 3 x1\n"
            "Subject To\n"
            " c0: x0 + x1 >= 1\n"
            "Binary\n"
            " x0 x1\n"
            "End\n"
        )
        m = printemps.IPModel()
        m.read_file(str(lp_path))
        res = m.solve(_quiet_option())
        assert res.solution.objective() == 2.0

        with pytest.raises(RuntimeError):
            printemps.IPModel().read_file(str(tmp_path / "unsupported.txt"))

    def test_solve(self):
        # Basic solve with and without option + resolve forbidden
        m = printemps.IPModel("solve_test")
        x = m.create_variables("x", 2, 0, 1)
        m.create_constraint("c", x(0) + x(1) >= 1)
        m.minimize(2 * x(0) + 3 * x(1))

        opt = _quiet_option()
        res = m.solve(opt)
        assert res.solution.is_feasible() is True
        assert res.solution.objective() == 2.0
        assert res.solution.termination_status() == res.status.termination_status

        with pytest.raises(RuntimeError):
            m.solve(opt)
        with pytest.raises(RuntimeError):
            m.solve()
        with pytest.raises(RuntimeError):
            printemps.solve(m, opt)

        # Infeasible model
        m_inf = printemps.IPModel("infeasible_test")
        y = m_inf.create_variables("y", 2, 0, 1)
        m_inf.create_constraint("c1", y(0) + y(1) <= 0)
        m_inf.create_constraint("c2", y(0) + y(1) >= 2)
        m_inf.minimize(y(0) + y(1))
        opt_inf = _quiet_option()
        opt_inf.cdcl.is_enabled = True
        res_inf = m_inf.solve(opt_inf)
        assert res_inf.solution.is_feasible() is False
        assert res_inf.solution.is_proven_infeasible() is True
        assert res_inf.status.termination_status == printemps.TerminationStatus.INFEASIBLE

        # Reach target objective
        m_tgt = printemps.IPModel("target_test")
        z = m_tgt.create_variables("z", 2, 0, 1)
        m_tgt.create_constraint("c", z(0) + z(1) >= 1)
        m_tgt.minimize(2 * z(0) + 3 * z(1))
        opt_tgt = _quiet_option()
        opt_tgt.general.target_objective_value = 3.0
        res_tgt = m_tgt.solve(opt_tgt)
        assert res_tgt.solution.is_feasible() is True
        assert res_tgt.solution.objective() <= 3.0

    def test_create_variable(self):
        m = printemps.IPModel()
        a = m.create_variable("a")
        b = m.create_variable("b", -3, 7)
        assert a.number_of_elements() == 1
        assert b.number_of_elements() == 1
        assert b(0).lower_bound() == -3
        assert b(0).upper_bound() == 7

    def test_create_variables(self):
        m = printemps.IPModel()
        v1 = m.create_variables("v1", 4)
        v2 = m.create_variables("v2", 4, 0, 5)
        v3 = m.create_variables("v3", [2, 3])
        v4 = m.create_variables("v4", [2, 3], -1, 2)
        assert v1.shape() == [4]
        assert v2.shape() == [4] and v2(0).upper_bound() == 5
        assert v3.shape() == [2, 3]
        assert v4.shape() == [2, 3] and v4(1, 2).lower_bound() == -1

    def test_create_expression(self):
        m = printemps.IPModel()
        a = m.create_variable("a", 0, 5)
        a.set_value(3)
        e_empty = m.create_expression("e_empty")
        e_from_var = m.create_expression("e_from_var", a)
        e_from_expr = m.create_expression("e_from_expr", 2 * a + 1)
        assert e_empty.to_expression().evaluate() == 0.0
        assert e_from_var.to_expression().evaluate() == 3.0
        assert e_from_expr.to_expression().evaluate() == 7.0

    def test_create_expressions(self):
        m = printemps.IPModel()
        e1 = m.create_expressions("e1", 3)
        e2 = m.create_expressions("e2", [2, 4])
        assert e1.shape() == [3]
        assert e2.shape() == [2, 4]

    def test_create_constraint(self):
        m = printemps.IPModel()
        a = m.create_variable("a", 0, 10)
        c_empty = m.create_constraint("c_empty")
        c_bound = m.create_constraint("c_bound", a >= 4)
        assert c_empty.number_of_elements() == 1
        assert c_bound.number_of_elements() == 1
        c_empty.disable()
        m.minimize(a)
        res = m.solve(_quiet_option())
        assert res.solution.variables("a").value() == 4

    def test_create_constraints(self):
        m = printemps.IPModel()
        g1 = m.create_constraints("g1", 3)
        g2 = m.create_constraints("g2", [2, 3])
        assert g1.shape() == [3]
        assert g2.shape() == [2, 3]

    def test_minimize(self):
        m = printemps.IPModel()
        x = m.create_variable("x", 2, 8)
        m.minimize(x)
        res = m.solve(_quiet_option())
        assert res.solution.objective() == 2.0

    def test_maximize(self):
        m = printemps.IPModel()
        x = m.create_variable("x", 2, 8)
        m.maximize(x)
        res = m.solve(_quiet_option())
        assert res.solution.objective() == 8.0
