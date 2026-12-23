/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
// Python bindings for the printemps C++ integer linear programming solver.
//
// Only the Model<int, double> instantiation (alias IPModel) is exposed,
// matching what the C++ examples and the standalone executable use.

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/operators.h>
#include <pybind11/functional.h>

#include <memory>
#include <string>
#include <vector>

#include <printemps.h>

namespace py = pybind11;
namespace pp = printemps;
namespace mc = printemps::model_component;

using Var              = mc::Variable<int, double>;
using VarProxy         = mc::VariableProxy<int, double>;
using Expr             = mc::Expression<int, double>;
using ExprProxy        = mc::ExpressionProxy<int, double>;
using Cons             = mc::Constraint<int, double>;
using ConsProxy        = mc::ConstraintProxy<int, double>;
using Model            = pp::model::Model<int, double>;
using Result           = pp::solver::Result<int, double>;
using Status           = pp::solver::Status<int, double>;
using NamedSol         = pp::solution::NamedSolution<int, double>;
using SparseSol        = pp::solution::SparseSolution<int, double>;
using SolArchive       = pp::solution::SolutionArchive<int, double>;
using IntValueProxy    = pp::multi_array::ValueProxy<int>;
using DoubleValueProxy = pp::multi_array::ValueProxy<double>;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Convert a Python key (int / tuple / list) to std::vector<int>. Used for
// proxy indexing where the C++ side accepts either a flat int or a multi-dim
// std::vector<int>.
static std::vector<int> key_to_index(const py::object &key) {
    std::vector<int> idx;
    if (py::isinstance<py::int_>(key)) {
        idx.push_back(key.cast<int>());
    } else if (py::isinstance<py::tuple>(key) ||
               py::isinstance<py::list>(key)) {
        for (auto k : key) {
            idx.push_back(k.cast<int>());
        }
    } else {
        throw py::type_error(
            "Index must be an int, a tuple of ints, or a list of ints.");
    }
    return idx;
}

// Validate multi-dimensional indices against proxy.shape() (C++ convention:
// negative or out-of-range indices raise Python IndexError instead of UB).
template <class T_Proxy>
static void validate_indices(const T_Proxy          &a_PROXY,
                             const std::vector<int> &a_INDICES) {
    const auto &SHAPE = a_PROXY.shape();
    if (a_INDICES.size() != SHAPE.size()) {
        throw py::index_error("Index dimension mismatch: expected " +
                              std::to_string(SHAPE.size()) + ", got " +
                              std::to_string(a_INDICES.size()) + ".");
    }
    for (std::size_t i = 0; i < SHAPE.size(); i++) {
        if (a_INDICES[i] < 0 || a_INDICES[i] >= SHAPE[i]) {
            throw py::index_error("Index " + std::to_string(a_INDICES[i]) +
                                  " is out of bounds for axis " +
                                  std::to_string(i) + " with size " +
                                  std::to_string(SHAPE[i]) + ".");
        }
    }
}

// Helper: convert an int / Variable / Expression Python object into an Expr.
// Used for arithmetic on the Python side where the operand types are mixed.
static Expr to_expr(const py::object &obj) {
    if (py::isinstance<py::int_>(obj)) {
        Expr e = Expr::create_instance();
        e      = obj.cast<int>();
        return e;
    }
    if (py::isinstance<py::float_>(obj)) {
        Expr e = Expr::create_instance();
        e      = obj.cast<double>();
        return e;
    }
    try {
        return obj.cast<const Expr &>().copy();
    } catch (const py::cast_error &) {
    }
    try {
        return obj.cast<const Var &>().to_expression();
    } catch (const py::cast_error &) {
    }
    try {
        return obj.cast<const VarProxy &>().to_expression();
    } catch (const py::cast_error &) {
    }
    try {
        return obj.cast<const ExprProxy &>().to_expression();
    } catch (const py::cast_error &) {
    }
    throw py::type_error(
        "Operand must be an int, Variable, Expression, VariableProxy "
        "(scalar), or ExpressionProxy (scalar).");
}

// ---------------------------------------------------------------------------
// Module
// ---------------------------------------------------------------------------

PYBIND11_MODULE(_printemps, m) {
    m.doc() =
        "Python bindings for printemps "
        "(integer linear programming solver).";
    m.attr("__version__") = pp::constant::VERSION;

    // ----- Range enum -----------------------------------------------------
    py::enum_<mc::Range>(m, "Range",
                         "Sentinel for partial multi-dimensional indexing. "
                         "Use Range.All to denote 'all elements along this "
                         "axis' in selection/dot/sum.")
        .value("All", mc::Range::All)
        .export_values();

    // ----- Verbosity / mode enums ----------------------------------------
    py::enum_<pp::option::verbose::Verbose>(m, "Verbose")
        .value("Off", pp::option::verbose::Off)
        .value("Warning", pp::option::verbose::Warning)
        .value("Minimal", pp::option::verbose::Minimal)
        .value("Outer", pp::option::verbose::Outer)
        .value("Inner", pp::option::verbose::Inner)
        .value("Full", pp::option::verbose::Full)
        .value("Debug", pp::option::verbose::Debug);

    py::enum_<pp::option::tabu_mode::TabuMode>(m, "TabuMode")
        .value("All", pp::option::tabu_mode::All)
        .value("Any", pp::option::tabu_mode::Any);

    py::enum_<pp::option::selection_mode::SelectionMode>(m, "SelectionMode")
        .value("Off", pp::option::selection_mode::Off)
        .value("Defined", pp::option::selection_mode::Defined)
        .value("Smaller", pp::option::selection_mode::Smaller)
        .value("Larger", pp::option::selection_mode::Larger)
        .value("Independent", pp::option::selection_mode::Independent)
        .value("UserDefined", pp::option::selection_mode::UserDefined);

    py::enum_<pp::option::algorithm_type::AlgorithmType>(m, "AlgorithmType")
        .value("PDLP", pp::option::algorithm_type::PDLP)
        .value("CDCL", pp::option::algorithm_type::CDCL)
        .value("LagrangeDual", pp::option::algorithm_type::LagrangeDual)
        .value("LocalSearch", pp::option::algorithm_type::LocalSearch)
        .value("TabuSearch", pp::option::algorithm_type::TabuSearch);

    py::enum_<pp::option::tabu_search_restart_mode::TabuSearchRestartMode>(
        m, "TabuSearchRestartMode")
        .value("Simple", pp::option::tabu_search_restart_mode::Simple)
        .value("Smart", pp::option::tabu_search_restart_mode::Smart);

    py::enum_<pp::option::chain_move_reduce_mode::ChainMoveReduceMode>(
        m, "ChainMoveReduceMode")
        .value("OverlapRate", pp::option::chain_move_reduce_mode::OverlapRate)
        .value("Shuffle", pp::option::chain_move_reduce_mode::Shuffle);

    py::enum_<
        pp::option::improvability_screening_mode::ImprovabilityScreeningMode>(
        m, "ImprovabilityScreeningMode")
        .value("Off", pp::option::improvability_screening_mode::Off)
        .value("Soft", pp::option::improvability_screening_mode::Soft)
        .value("Aggressive",
               pp::option::improvability_screening_mode::Aggressive)
        .value("Intensive", pp::option::improvability_screening_mode::Intensive)
        .value("Automatic",
               pp::option::improvability_screening_mode::Automatic);

    py::enum_<pp::option::pdlp_target::PDLPTarget>(m, "PDLPTarget")
        .value("Binary", pp::option::pdlp_target::Binary)
        .value("All", pp::option::pdlp_target::All);

    py::enum_<pp::option::cdcl_restart_mode::CDCLRestartMode>(m,
                                                              "CDCLRestartMode")
        .value("Geometric", pp::option::cdcl_restart_mode::Geometric)
        .value("Luby", pp::option::cdcl_restart_mode::Luby)
        .value("Adaptive", pp::option::cdcl_restart_mode::Adaptive);

    py::enum_<pp::solution::SortMode>(m, "SortMode")
        .value("Off", pp::solution::SortMode::Off)
        .value("Ascending", pp::solution::SortMode::Ascending)
        .value("Descending", pp::solution::SortMode::Descending);

    py::enum_<pp::solver::TerminationStatus>(m, "TerminationStatus")
        .value("UNKNOWN", pp::solver::TerminationStatus::UNKNOWN)
        .value("OPTIMAL", pp::solver::TerminationStatus::OPTIMAL)
        .value("FEASIBLE", pp::solver::TerminationStatus::FEASIBLE)
        .value("INFEASIBLE", pp::solver::TerminationStatus::INFEASIBLE)
        .value("TIME_OVER", pp::solver::TerminationStatus::TIME_OVER)
        .value("ITERATION_OVER", pp::solver::TerminationStatus::ITERATION_OVER)
        .value("INTERRUPTION", pp::solver::TerminationStatus::INTERRUPTION)
        .value("REACH_TARGET", pp::solver::TerminationStatus::REACH_TARGET)
        .export_values();

    // ----- Variable -------------------------------------------------------
    // Variable has deleted copy constructor; pybind11 must never own or copy
    // it. Always returned by reference from a VariableProxy that lives inside
    // the Model.
    py::class_<Var, std::unique_ptr<Var, py::nodelete>>(m, "Variable")
        .def("value", &Var::value)
        .def("set_value", &Var::set_value, py::arg("value"))
        .def("fix", &Var::fix)
        .def("unfix", &Var::unfix)
        .def("is_fixed", &Var::is_fixed)
        .def("fix_by", &Var::fix_by, py::arg("value"))
        .def("lower_bound", &Var::lower_bound)
        .def("upper_bound", &Var::upper_bound)
        .def("set_bound", &Var::set_bound, py::arg("lower"), py::arg("upper"))
        .def("to_expression", &Var::to_expression)
        // Unary operators
        .def("__neg__", [](const Var &v) { return -v.to_expression(); })
        .def("__pos__", [](const Var &v) { return v.to_expression(); })
        // Binary arithmetic; rely on to_expr() to coerce the right-hand side.
        .def("__add__",
             [](const Var &v, const py::object &o) {
                 return v.to_expression() + to_expr(o);
             })
        .def("__radd__",
             [](const Var &v, const py::object &o) {
                 return to_expr(o) + v.to_expression();
             })
        .def("__sub__",
             [](const Var &v, const py::object &o) {
                 return v.to_expression() - to_expr(o);
             })
        .def("__rsub__",
             [](const Var &v, const py::object &o) {
                 return to_expr(o) - v.to_expression();
             })
        .def("__mul__",
             [](const Var &v, int c) { return v.to_expression() * c; })
        .def("__mul__",
             [](const Var &v, double c) { return v.to_expression() * c; })
        .def("__rmul__",
             [](const Var &v, int c) { return v.to_expression() * c; })
        .def("__rmul__",
             [](const Var &v, double c) { return v.to_expression() * c; })
        // Comparison: build constraint
        .def("__le__",
             [](const Var &v, const py::object &o) {
                 return v.to_expression() - to_expr(o) <= 0;
             })
        .def("__ge__",
             [](const Var &v, const py::object &o) {
                 return v.to_expression() - to_expr(o) >= 0;
             })
        .def("__eq__", [](const Var &v, const py::object &o) {
            return v.to_expression() - to_expr(o) == 0;
        });

    // ----- Expression -----------------------------------------------------
    // Expression has private default ctor; build via Expr::create_instance.
    py::class_<Expr>(m, "Expression")
        .def(py::init([] { return Expr::create_instance(); }))
        .def("value", &Expr::value)
        .def("evaluate", py::overload_cast<>(&Expr::evaluate, py::const_))
        .def("constant_value", &Expr::constant_value)
        .def("is_enabled", &Expr::is_enabled)
        .def("enable", &Expr::enable)
        .def("disable", &Expr::disable)
        .def("copy", &Expr::copy)
        // Unary
        .def("__neg__", [](const Expr &e) { return -e; })
        .def("__pos__", [](const Expr &e) { return +e; })
        // Binary arithmetic
        .def("__add__",
             [](const Expr &e, const py::object &o) { return e + to_expr(o); })
        .def("__radd__",
             [](const Expr &e, const py::object &o) { return to_expr(o) + e; })
        .def("__sub__",
             [](const Expr &e, const py::object &o) { return e - to_expr(o); })
        .def("__rsub__",
             [](const Expr &e, const py::object &o) { return to_expr(o) - e; })
        .def("__mul__", [](const Expr &e, int c) { return e * c; })
        .def("__mul__", [](const Expr &e, double c) { return e * c; })
        .def("__rmul__", [](const Expr &e, int c) { return e * c; })
        .def("__rmul__", [](const Expr &e, double c) { return e * c; })
        .def("__truediv__", [](const Expr &e, int c) { return e / c; })
        .def("__truediv__", [](const Expr &e, double c) { return e / c; })
        // In-place arithmetic; mutates the underlying Expression. Combined
        // with reference_internal on proxy::__call__ this lets users write
        //     expr_proxy(i, j, k) += x(n, m, k)
        // mirroring the C++ Expression& += Variable usage in sudoku.cpp.
        .def(
            "__iadd__",
            [](Expr &self, const py::object &o) -> Expr & {
                self += to_expr(o);
                return self;
            },
            py::return_value_policy::reference)
        .def(
            "__isub__",
            [](Expr &self, const py::object &o) -> Expr & {
                self -= to_expr(o);
                return self;
            },
            py::return_value_policy::reference)
        .def(
            "__imul__",
            [](Expr &self, int c) -> Expr & {
                self *= c;
                return self;
            },
            py::return_value_policy::reference)
        .def(
            "__imul__",
            [](Expr &self, double c) -> Expr & {
                self *= c;
                return self;
            },
            py::return_value_policy::reference)
        // Comparison
        .def("__le__", [](const Expr       &e,
                          const py::object &o) { return e - to_expr(o) <= 0; })
        .def("__ge__", [](const Expr       &e,
                          const py::object &o) { return e - to_expr(o) >= 0; })
        .def("__eq__", [](const Expr &e, const py::object &o) {
            return e - to_expr(o) == 0;
        });

    // ----- VariableProxy --------------------------------------------------
    // VariableProxy is owned by Model; never let pybind11 own it.
    py::class_<VarProxy, std::unique_ptr<VarProxy, py::nodelete>>(
        m, "VariableProxy")
        .def("number_of_elements", &VarProxy::number_of_elements)
        .def("number_of_dimensions", &VarProxy::number_of_dimensions)
        .def("shape", &VarProxy::shape)
        .def("set_bound", &VarProxy::set_bound, py::arg("lower"),
             py::arg("upper"))
        // Multi-dim element access via __call__(*args)
        .def(
            "__call__",
            [](VarProxy &self, py::args args) -> Var & {
                std::vector<int> indices;
                indices.reserve(args.size());
                for (auto a : args) {
                    indices.push_back(a.cast<int>());
                }
                validate_indices(self, indices);
                return self(indices);
            },
            py::return_value_policy::reference_internal)
        // Pythonic indexing via __getitem__ (int or tuple)
        .def(
            "__getitem__",
            [](VarProxy &self, const py::object &key) -> Var & {
                const auto INDICES = key_to_index(key);
                validate_indices(self, INDICES);
                return self(INDICES);
            },
            py::return_value_policy::reference_internal)
        // x[i] = 0 to assign initial value, mirrors C++ x(i) = 0.
        .def("__setitem__",
             [](VarProxy &self, const py::object &key, int value) {
                 const auto INDICES = key_to_index(key);
                 validate_indices(self, INDICES);
                 self(INDICES).set_value(value);
             })
        // Aggregations
        .def("sum", py::overload_cast<>(&VarProxy::sum, py::const_))
        .def("sum",
             py::overload_cast<const std::vector<int> &>(&VarProxy::sum,
                                                         py::const_),
             py::arg("indices"))
        .def(
            "dot",
            [](VarProxy &self, const std::vector<double> &coeffs) {
                return self.dot(coeffs);
            },
            py::arg("coefficients"))
        .def(
            "dot",
            [](VarProxy &self, const std::vector<int> &coeffs) {
                return self.dot(coeffs);
            },
            py::arg("coefficients"))
        .def(
            "dot",
            [](VarProxy &self, const std::vector<int> &indices,
               const std::vector<double> &coeffs) {
                return self.dot(indices, coeffs);
            },
            py::arg("indices"), py::arg("coefficients"))
        .def(
            "dot",
            [](VarProxy &self, const std::vector<int> &indices,
               const std::vector<int> &coeffs) {
                return self.dot(indices, coeffs);
            },
            py::arg("indices"), py::arg("coefficients"))
        .def("selection", py::overload_cast<>(&VarProxy::selection, py::const_))
        .def("selection",
             py::overload_cast<const std::vector<int> &>(&VarProxy::selection,
                                                         py::const_),
             py::arg("indices"))
        // Singleton-only helpers (mirror C++): allow x.value(), x.fix_by(...)
        .def("value", &VarProxy::value)
        .def("set_value", &VarProxy::set_value, py::arg("value"))
        .def("fix_by", &VarProxy::fix_by, py::arg("value"))
        .def("to_expression", &VarProxy::to_expression)
        // Singleton arithmetic / comparison: enable usage like
        //     model.create_constraint("c", proxy <= 200)
        // when proxy holds a single element (returned by create_expression).
        // For multi-element proxies these will throw at the C++ layer.
        .def("__neg__",
             [](const VarProxy &self) { return -self.to_expression(); })
        .def("__pos__",
             [](const VarProxy &self) { return self.to_expression(); })
        .def("__add__",
             [](const VarProxy &self, const py::object &o) {
                 return self.to_expression() + to_expr(o);
             })
        .def("__radd__",
             [](const VarProxy &self, const py::object &o) {
                 return to_expr(o) + self.to_expression();
             })
        .def("__sub__",
             [](const VarProxy &self, const py::object &o) {
                 return self.to_expression() - to_expr(o);
             })
        .def("__rsub__",
             [](const VarProxy &self, const py::object &o) {
                 return to_expr(o) - self.to_expression();
             })
        .def("__mul__", [](const VarProxy &self,
                           int c) { return self.to_expression() * c; })
        .def("__mul__", [](const VarProxy &self,
                           double c) { return self.to_expression() * c; })
        .def("__rmul__", [](const VarProxy &self,
                            int c) { return self.to_expression() * c; })
        .def("__rmul__", [](const VarProxy &self,
                            double c) { return self.to_expression() * c; })
        .def("__le__",
             [](const VarProxy &self, const py::object &o) {
                 return self.to_expression() - to_expr(o) <= 0;
             })
        .def("__ge__",
             [](const VarProxy &self, const py::object &o) {
                 return self.to_expression() - to_expr(o) >= 0;
             })
        .def("__eq__", [](const VarProxy &self, const py::object &o) {
            return self.to_expression() - to_expr(o) == 0;
        });

    // ----- ExpressionProxy -----------------------------------------------
    py::class_<ExprProxy, std::unique_ptr<ExprProxy, py::nodelete>>(
        m, "ExpressionProxy")
        .def("number_of_elements", &ExprProxy::number_of_elements)
        .def("number_of_dimensions", &ExprProxy::number_of_dimensions)
        .def("shape", &ExprProxy::shape)
        .def("disable", py::overload_cast<>(&ExprProxy::disable))
        .def("enable", py::overload_cast<>(&ExprProxy::enable))
        .def(
            "__call__",
            [](ExprProxy &self, py::args args) -> Expr & {
                std::vector<int> indices;
                indices.reserve(args.size());
                for (auto a : args) {
                    indices.push_back(a.cast<int>());
                }
                validate_indices(self, indices);
                return self(indices);
            },
            py::return_value_policy::reference_internal)
        .def(
            "__getitem__",
            [](ExprProxy &self, const py::object &key) -> Expr & {
                const auto INDICES = key_to_index(key);
                validate_indices(self, INDICES);
                return self(INDICES);
            },
            py::return_value_policy::reference_internal)
        // f[i] = expr  →  proxy(idx) = expr  (mirrors C++ f(i) = expr)
        .def("__setitem__",
             [](ExprProxy &self, const py::object &key,
                const py::object &value) {
                 const auto INDICES = key_to_index(key);
                 validate_indices(self, INDICES);
                 self(INDICES) = to_expr(value);
             })
        .def("sum", py::overload_cast<>(&ExprProxy::sum, py::const_))
        // Singleton helpers for `objective += term` style usage.
        .def("to_expression", &ExprProxy::to_expression)
        .def(
            "__iadd__",
            [](ExprProxy &self, const py::object &o) -> ExprProxy & {
                self += to_expr(o);
                return self;
            },
            py::return_value_policy::reference)
        .def("__neg__",
             [](const ExprProxy &self) { return -self.to_expression(); })
        .def("__pos__",
             [](const ExprProxy &self) { return self.to_expression(); })
        .def("__add__",
             [](const ExprProxy &self, const py::object &o) {
                 return self.to_expression() + to_expr(o);
             })
        .def("__radd__",
             [](const ExprProxy &self, const py::object &o) {
                 return to_expr(o) + self.to_expression();
             })
        .def("__sub__",
             [](const ExprProxy &self, const py::object &o) {
                 return self.to_expression() - to_expr(o);
             })
        .def("__rsub__",
             [](const ExprProxy &self, const py::object &o) {
                 return to_expr(o) - self.to_expression();
             })
        .def("__mul__", [](const ExprProxy &self,
                           int c) { return self.to_expression() * c; })
        .def("__mul__", [](const ExprProxy &self,
                           double c) { return self.to_expression() * c; })
        .def("__rmul__", [](const ExprProxy &self,
                            int c) { return self.to_expression() * c; })
        .def("__rmul__", [](const ExprProxy &self,
                            double c) { return self.to_expression() * c; })
        .def("__le__",
             [](const ExprProxy &self, const py::object &o) {
                 return self.to_expression() - to_expr(o) <= 0;
             })
        .def("__ge__",
             [](const ExprProxy &self, const py::object &o) {
                 return self.to_expression() - to_expr(o) >= 0;
             })
        .def("__eq__", [](const ExprProxy &self, const py::object &o) {
            return self.to_expression() - to_expr(o) == 0;
        });

    // ----- Constraint -----------------------------------------------------
    // Constraint has private default ctor; build via Cons::create_instance.
    py::class_<Cons>(m, "Constraint")
        .def(py::init([] { return Cons::create_instance(); }))
        .def("name", &Cons::name)
        .def("is_enabled", &Cons::is_enabled)
        .def("enable", &Cons::enable)
        .def("disable", &Cons::disable);

    // ----- ConstraintProxy -----------------------------------------------
    py::class_<ConsProxy, std::unique_ptr<ConsProxy, py::nodelete>>(
        m, "ConstraintProxy")
        .def("number_of_elements", &ConsProxy::number_of_elements)
        .def("number_of_dimensions", &ConsProxy::number_of_dimensions)
        .def("shape", &ConsProxy::shape)
        .def("disable", py::overload_cast<>(&ConsProxy::disable))
        .def("enable", py::overload_cast<>(&ConsProxy::enable))
        .def(
            "__call__",
            [](ConsProxy &self, py::args args) -> Cons & {
                std::vector<int> indices;
                indices.reserve(args.size());
                for (auto a : args) {
                    indices.push_back(a.cast<int>());
                }
                validate_indices(self, indices);
                return self(indices);
            },
            py::return_value_policy::reference_internal)
        .def(
            "__getitem__",
            [](ConsProxy &self, const py::object &key) -> Cons & {
                const auto INDICES = key_to_index(key);
                validate_indices(self, INDICES);
                return self(INDICES);
            },
            py::return_value_policy::reference_internal)
        // g[i] = constraint  →  proxy(idx) = constraint
        .def("__setitem__",
             [](ConsProxy &self, const py::object &key, const Cons &c) {
                 const auto INDICES = key_to_index(key);
                 validate_indices(self, INDICES);
                 self(INDICES) = c;
             });

    // ----- ValueProxy<int> / <double> ------------------------------------
    // These are returned by NamedSolution::variables(name) etc. They live as
    // long as the NamedSolution that produced them, so reference_internal.
    py::class_<IntValueProxy>(m, "IntValueProxy")
        .def("number_of_elements", &IntValueProxy::number_of_elements)
        .def("number_of_dimensions", &IntValueProxy::number_of_dimensions)
        .def("shape", &IntValueProxy::shape)
        .def("value", py::overload_cast<>(&IntValueProxy::value, py::const_))
        .def("flat_indexed_values",
             py::overload_cast<>(&IntValueProxy::flat_indexed_values,
                                 py::const_))
        .def("__call__",
             [](const IntValueProxy &self, py::args args) {
                 std::vector<int> indices;
                 indices.reserve(args.size());
                 for (auto a : args) {
                     indices.push_back(a.cast<int>());
                 }
                 validate_indices(self, indices);
                 return self.values(indices);
             })
        .def(
            "values",
            [](const IntValueProxy &self, const std::vector<int> &indices) {
                validate_indices(self, indices);
                return self.values(indices);
            },
            py::arg("indices"))
        .def("__getitem__",
             [](const IntValueProxy &self, const py::object &key) {
                 const auto INDICES = key_to_index(key);
                 validate_indices(self, INDICES);
                 return self.values(INDICES);
             });

    py::class_<DoubleValueProxy>(m, "DoubleValueProxy")
        .def("number_of_elements", &DoubleValueProxy::number_of_elements)
        .def("number_of_dimensions", &DoubleValueProxy::number_of_dimensions)
        .def("shape", &DoubleValueProxy::shape)
        .def("value", py::overload_cast<>(&DoubleValueProxy::value, py::const_))
        .def("flat_indexed_values",
             py::overload_cast<>(&DoubleValueProxy::flat_indexed_values,
                                 py::const_))
        .def("__call__",
             [](const DoubleValueProxy &self, py::args args) {
                 std::vector<int> indices;
                 indices.reserve(args.size());
                 for (auto a : args) {
                     indices.push_back(a.cast<int>());
                 }
                 validate_indices(self, indices);
                 return self.values(indices);
             })
        .def(
            "values",
            [](const DoubleValueProxy &self, const std::vector<int> &indices) {
                validate_indices(self, indices);
                return self.values(indices);
            },
            py::arg("indices"))
        .def("__getitem__",
             [](const DoubleValueProxy &self, const py::object &key) {
                 const auto INDICES = key_to_index(key);
                 validate_indices(self, INDICES);
                 return self.values(INDICES);
             });

    // ----- Model (IPModel) -----------------------------------------------
    py::class_<Model>(
        m, "IPModel",
        "Integer linear programming model (mirrors printemps::model::IPModel).")
        .def(py::init<>())
        .def(py::init<const std::string &>(), py::arg("name"))
        .def("name", &Model::name)
        .def("set_name", &Model::set_name, py::arg("name"))
        .def("is_solved", &Model::is_solved)
        .def("is_minimization", &Model::is_minimization)
        .def("is_defined_objective", &Model::is_defined_objective)
        .def("read_mps", &Model::read_mps, py::arg("path"),
             py::arg("accept_continuous") = false)
        .def("read_lp", &Model::read_lp, py::arg("path"),
             py::arg("accept_continuous") = false)
        .def("read_opb", &Model::read_opb, py::arg("path"))
        .def("read_wcnf", &Model::read_wcnf, py::arg("path"))
        .def("read_file", &Model::read_file, py::arg("path"),
             py::arg("accept_continuous") = false)
        .def(
            "solve",
            [](Model &self, const pp::option::Option *option) {
                py::gil_scoped_release release;
                if (option == nullptr) {
                    return self.solve();
                }
                return self.solve(*option);
            },
            py::arg("option") = nullptr, py::keep_alive<0, 1>(),
            "Solve this model. Raises RuntimeError if called more than once "
            "on the same model. Returns a Result containing the named "
            "solution and solver status.")
        // create_variable(name) — scalar variable. Lambdas are used
        // throughout the create_* family to avoid py::overload_cast picking
        // up Model's templated overloads, whose instantiations would
        // collide with the non-templated Expression& / Constraint& versions.
        .def(
            "create_variable",
            [](Model &self, const std::string &name) -> VarProxy & {
                return self.create_variable(name);
            },
            py::arg("name"), py::return_value_policy::reference_internal)
        .def(
            "create_variable",
            [](Model &self, const std::string &name, int lower,
               int upper) -> VarProxy & {
                return self.create_variable(name, lower, upper);
            },
            py::arg("name"), py::arg("lower"), py::arg("upper"),
            py::return_value_policy::reference_internal)
        .def(
            "create_variables",
            [](Model &self, const std::string &name,
               int number_of_elements) -> VarProxy & {
                return self.create_variables(name, number_of_elements);
            },
            py::arg("name"), py::arg("number_of_elements"),
            py::return_value_policy::reference_internal)
        .def(
            "create_variables",
            [](Model &self, const std::string &name, int number_of_elements,
               int lower, int upper) -> VarProxy & {
                return self.create_variables(name, number_of_elements, lower,
                                             upper);
            },
            py::arg("name"), py::arg("number_of_elements"), py::arg("lower"),
            py::arg("upper"), py::return_value_policy::reference_internal)
        .def(
            "create_variables",
            [](Model &self, const std::string &name,
               const std::vector<int> &shape) -> VarProxy & {
                return self.create_variables(name, shape);
            },
            py::arg("name"), py::arg("shape"),
            py::return_value_policy::reference_internal)
        .def(
            "create_variables",
            [](Model &self, const std::string &name,
               const std::vector<int> &shape, int lower,
               int upper) -> VarProxy & {
                return self.create_variables(name, shape, lower, upper);
            },
            py::arg("name"), py::arg("shape"), py::arg("lower"),
            py::arg("upper"), py::return_value_policy::reference_internal)
        .def(
            "create_expression",
            [](Model &self, const std::string &name) -> ExprProxy & {
                return self.create_expression(name);
            },
            py::arg("name"), py::return_value_policy::reference_internal)
        .def(
            "create_expression",
            [](Model &self, const std::string &name,
               const py::object &obj) -> ExprProxy & {
                return self.create_expression(name, to_expr(obj));
            },
            py::arg("name"), py::arg("expression"),
            py::return_value_policy::reference_internal)
        .def(
            "create_expressions",
            [](Model &self, const std::string &name,
               int number_of_elements) -> ExprProxy & {
                return self.create_expressions(name, number_of_elements);
            },
            py::arg("name"), py::arg("number_of_elements"),
            py::return_value_policy::reference_internal)
        .def(
            "create_expressions",
            [](Model &self, const std::string &name,
               const std::vector<int> &shape) -> ExprProxy & {
                return self.create_expressions(name, shape);
            },
            py::arg("name"), py::arg("shape"),
            py::return_value_policy::reference_internal)
        .def(
            "create_constraint",
            [](Model &self, const std::string &name) -> ConsProxy & {
                return self.create_constraint(name);
            },
            py::arg("name"), py::return_value_policy::reference_internal)
        .def(
            "create_constraint",
            [](Model &self, const std::string &name,
               const Cons &constraint) -> ConsProxy & {
                return self.create_constraint(name, constraint);
            },
            py::arg("name"), py::arg("constraint"),
            py::return_value_policy::reference_internal)
        .def(
            "create_constraints",
            [](Model &self, const std::string &name,
               int number_of_elements) -> ConsProxy & {
                return self.create_constraints(name, number_of_elements);
            },
            py::arg("name"), py::arg("number_of_elements"),
            py::return_value_policy::reference_internal)
        .def(
            "create_constraints",
            [](Model &self, const std::string &name,
               const std::vector<int> &shape) -> ConsProxy & {
                return self.create_constraints(name, shape);
            },
            py::arg("name"), py::arg("shape"),
            py::return_value_policy::reference_internal)
        // Objective
        .def(
            "minimize",
            [](Model &self, const py::object &obj) {
                self.minimize(to_expr(obj));
            },
            py::arg("expression"))
        .def(
            "maximize",
            [](Model &self, const py::object &obj) {
                self.maximize(to_expr(obj));
            },
            py::arg("expression"));

    // ----- Option (top-level + nested structs + JSON setup) --------------
    auto bind_constrained = [](auto &a_class, const char *a_name,
                               auto a_member) {
        using ClassType = typename std::decay_t<decltype(a_class)>::type;
        using MemberType =
            std::decay_t<decltype(std::declval<ClassType &>().*a_member)>;
        using ValueType = decltype(std::declval<const MemberType &>().value());
        a_class.def_property(
            a_name,
            [a_member](const ClassType &a_self) -> ValueType {
                return (a_self.*a_member).value();
            },
            [a_member](ClassType &a_self, const ValueType a_value) {
                a_self.*a_member = a_value;
            });
    };

    {
        auto cls = py::class_<pp::option::GeneralOption>(m, "GeneralOption");
        bind_constrained(cls, "time_max", &pp::option::GeneralOption::time_max);
        bind_constrained(cls, "target_objective_value",
                         &pp::option::GeneralOption::target_objective_value);
        bind_constrained(cls, "seed", &pp::option::GeneralOption::seed);
        cls.def_readwrite("algorithm_sequence",
                          &pp::option::GeneralOption::algorithm_sequence);
    }

    {
        auto cls = py::class_<pp::option::OutputOption>(m, "OutputOption");
        cls.def_readwrite("verbose", &pp::option::OutputOption::verbose)
            .def_readwrite("is_enabled_write_trend",
                           &pp::option::OutputOption::is_enabled_write_trend)
            .def_readwrite(
                "is_enabled_store_feasible_solutions",
                &pp::option::OutputOption::is_enabled_store_feasible_solutions);
        bind_constrained(
            cls, "feasible_solutions_capacity",
            &pp::option::OutputOption::feasible_solutions_capacity);
        cls.def_readwrite("is_enabled_print_search_behavior_summary",
                          &pp::option::OutputOption::
                              is_enabled_print_search_behavior_summary)
            .def_readwrite(
                "is_enabled_print_tree_summary",
                &pp::option::OutputOption::is_enabled_print_tree_summary)
            .def_readwrite("is_enabled_print_thread_count_optimizer_summary",
                           &pp::option::OutputOption::
                               is_enabled_print_thread_count_optimizer_summary)
            .def_readwrite("is_enabled_print_variable_update_summary",
                           &pp::option::OutputOption::
                               is_enabled_print_variable_update_summary)
            .def_readwrite("is_enabled_print_constraint_violation_summary",
                           &pp::option::OutputOption::
                               is_enabled_print_constraint_violation_summary)
            .def_readwrite("is_enabled_print_violation_and_penalty_summary",
                           &pp::option::OutputOption::
                               is_enabled_print_violation_and_penalty_summary)
            .def_readwrite("is_enabled_print_tabu_search_parameter",
                           &pp::option::OutputOption::
                               is_enabled_print_tabu_search_parameter);
    }

    {
        auto cls =
            py::class_<pp::option::NeighborhoodOption>(m, "NeighborhoodOption");
        cls.def_readwrite(
               "is_enabled_binary_move",
               &pp::option::NeighborhoodOption::is_enabled_binary_move)
            .def_readwrite(
                "is_enabled_integer_move",
                &pp::option::NeighborhoodOption::is_enabled_integer_move)
            .def_readwrite(
                "is_enabled_exclusive_or_move",
                &pp::option::NeighborhoodOption::is_enabled_exclusive_or_move)
            .def_readwrite(
                "is_enabled_exclusive_nor_move",
                &pp::option::NeighborhoodOption::is_enabled_exclusive_nor_move)
            .def_readwrite("is_enabled_inverted_integers_move",
                           &pp::option::NeighborhoodOption::
                               is_enabled_inverted_integers_move)
            .def_readwrite("is_enabled_balanced_integers_move",
                           &pp::option::NeighborhoodOption::
                               is_enabled_balanced_integers_move)
            .def_readwrite("is_enabled_constant_sum_integers_move",
                           &pp::option::NeighborhoodOption::
                               is_enabled_constant_sum_integers_move)
            .def_readwrite("is_enabled_constant_difference_integers_move",
                           &pp::option::NeighborhoodOption::
                               is_enabled_constant_difference_integers_move)
            .def_readwrite("is_enabled_constant_ratio_integers_move",
                           &pp::option::NeighborhoodOption::
                               is_enabled_constant_ratio_integers_move)
            .def_readwrite(
                "is_enabled_aggregation_move",
                &pp::option::NeighborhoodOption::is_enabled_aggregation_move)
            .def_readwrite(
                "is_enabled_precedence_move",
                &pp::option::NeighborhoodOption::is_enabled_precedence_move)
            .def_readwrite(
                "is_enabled_variable_bound_move",
                &pp::option::NeighborhoodOption::is_enabled_variable_bound_move)
            .def_readwrite("is_enabled_trinomial_exclusive_nor_move",
                           &pp::option::NeighborhoodOption::
                               is_enabled_trinomial_exclusive_nor_move)
            .def_readwrite(
                "is_enabled_soft_selection_move",
                &pp::option::NeighborhoodOption::is_enabled_soft_selection_move)
            .def_readwrite(
                "is_enabled_chain_move",
                &pp::option::NeighborhoodOption::is_enabled_chain_move)
            .def_readwrite(
                "is_enabled_two_flip_move",
                &pp::option::NeighborhoodOption::is_enabled_two_flip_move)
            .def_readwrite("is_enabled_partial_feasible_enumeration_move",
                           &pp::option::NeighborhoodOption::
                               is_enabled_partial_feasible_enumeration_move);
        bind_constrained(cls, "chain_move_capacity",
                         &pp::option::NeighborhoodOption::chain_move_capacity);
        cls.def_readwrite(
            "chain_move_reduce_mode",
            &pp::option::NeighborhoodOption::chain_move_reduce_mode);
        bind_constrained(
            cls, "chain_move_overlap_rate_threshold",
            &pp::option::NeighborhoodOption::chain_move_overlap_rate_threshold);
        cls.def_readwrite("selection_mode",
                          &pp::option::NeighborhoodOption::selection_mode)
            .def_readwrite(
                "improvability_screening_mode",
                &pp::option::NeighborhoodOption::improvability_screening_mode)
            .def_readwrite("is_enabled_integer_step_size_adjuster",
                           &pp::option::NeighborhoodOption::
                               is_enabled_integer_step_size_adjuster);
    }

    {
        auto cls =
            py::class_<pp::option::TabuSearchOption>(m, "TabuSearchOption");
        cls.def_readwrite("is_enabled",
                          &pp::option::TabuSearchOption::is_enabled);
        bind_constrained(cls, "outer_iteration_max",
                         &pp::option::TabuSearchOption::outer_iteration_max);
        bind_constrained(cls, "inner_iteration_max",
                         &pp::option::TabuSearchOption::inner_iteration_max);
        bind_constrained(cls, "outer_time_max",
                         &pp::option::TabuSearchOption::outer_time_max);
        bind_constrained(cls, "inner_time_max",
                         &pp::option::TabuSearchOption::inner_time_max);
        bind_constrained(cls, "log_interval",
                         &pp::option::TabuSearchOption::log_interval);
        bind_constrained(cls, "initial_tabu_tenure",
                         &pp::option::TabuSearchOption::initial_tabu_tenure);
        bind_constrained(
            cls, "tabu_tenure_randomize_rate",
            &pp::option::TabuSearchOption::tabu_tenure_randomize_rate);
        bind_constrained(
            cls, "initial_modification_fixed_rate",
            &pp::option::TabuSearchOption::initial_modification_fixed_rate);
        bind_constrained(
            cls, "initial_modification_randomize_rate",
            &pp::option::TabuSearchOption::initial_modification_randomize_rate);
        cls.def_readwrite("tabu_mode", &pp::option::TabuSearchOption::tabu_mode)
            .def_readwrite("restart_mode",
                           &pp::option::TabuSearchOption::restart_mode);
        bind_constrained(cls, "move_preserve_rate",
                         &pp::option::TabuSearchOption::move_preserve_rate);
        bind_constrained(
            cls, "frequency_penalty_coefficient",
            &pp::option::TabuSearchOption::frequency_penalty_coefficient);
        bind_constrained(
            cls, "lagrangian_penalty_coefficient",
            &pp::option::TabuSearchOption::lagrangian_penalty_coefficient);
        bind_constrained(cls, "pruning_rate_threshold",
                         &pp::option::TabuSearchOption::pruning_rate_threshold);
        cls.def_readwrite("is_enabled_shuffle",
                          &pp::option::TabuSearchOption::is_enabled_shuffle)
            .def_readwrite(
                "is_enabled_move_curtail",
                &pp::option::TabuSearchOption::is_enabled_move_curtail)
            .def_readwrite("is_enabled_automatic_tabu_tenure_adjustment",
                           &pp::option::TabuSearchOption::
                               is_enabled_automatic_tabu_tenure_adjustment)
            .def_readwrite("is_enabled_automatic_iteration_adjustment",
                           &pp::option::TabuSearchOption::
                               is_enabled_automatic_iteration_adjustment)
            .def_readwrite(
                "is_enabled_initial_modification",
                &pp::option::TabuSearchOption::is_enabled_initial_modification);
        bind_constrained(
            cls, "intensity_increase_count_threshold",
            &pp::option::TabuSearchOption::intensity_increase_count_threshold);
        bind_constrained(
            cls, "intensity_decrease_count_threshold",
            &pp::option::TabuSearchOption::intensity_decrease_count_threshold);
        bind_constrained(
            cls, "iteration_increase_rate",
            &pp::option::TabuSearchOption::iteration_increase_rate);
        cls.def_readwrite("is_enabled_ignore_tabu_if_global_incumbent",
                          &pp::option::TabuSearchOption::
                              is_enabled_ignore_tabu_if_global_incumbent);
        bind_constrained(
            cls, "number_of_initial_modification",
            &pp::option::TabuSearchOption::number_of_initial_modification);
    }

    {
        auto cls = py::class_<pp::option::ParallelOption>(m, "ParallelOption");
        cls.def_readwrite("is_enabled_move_evaluation_parallelization",
                          &pp::option::ParallelOption::
                              is_enabled_move_evaluation_parallelization)
            .def_readwrite(
                "is_enabled_cdcl_parallelization",
                &pp::option::ParallelOption::is_enabled_cdcl_parallelization)
            .def_readwrite("is_enabled_preprocess_parallelization",
                           &pp::option::ParallelOption::
                               is_enabled_preprocess_parallelization);
        bind_constrained(
            cls, "number_of_threads_move_evaluation",
            &pp::option::ParallelOption::number_of_threads_move_evaluation);
        bind_constrained(cls, "number_of_threads_cdcl",
                         &pp::option::ParallelOption::number_of_threads_cdcl);
        bind_constrained(
            cls, "number_of_threads_preprocess",
            &pp::option::ParallelOption::number_of_threads_preprocess);
        cls.def_readwrite(
            "is_enabled_thread_count_optimization",
            &pp::option::ParallelOption::is_enabled_thread_count_optimization);
        bind_constrained(cls, "thread_count_optimization_decay_factor",
                         &pp::option::ParallelOption::
                             thread_count_optimization_decay_factor);
    }

    {
        auto cls = py::class_<pp::option::PenaltyOption>(m, "PenaltyOption");
        bind_constrained(
            cls, "penalty_coefficient_relaxing_rate",
            &pp::option::PenaltyOption::penalty_coefficient_relaxing_rate);
        bind_constrained(
            cls, "penalty_coefficient_tightening_rate",
            &pp::option::PenaltyOption::penalty_coefficient_tightening_rate);
        bind_constrained(
            cls, "penalty_coefficient_pullback_rate",
            &pp::option::PenaltyOption::penalty_coefficient_pullback_rate);
        bind_constrained(
            cls, "penalty_coefficient_updating_balance",
            &pp::option::PenaltyOption::penalty_coefficient_updating_balance);
        bind_constrained(
            cls, "initial_penalty_coefficient",
            &pp::option::PenaltyOption::initial_penalty_coefficient);
        bind_constrained(
            cls, "penalty_coefficient_relaxing_rate_min",
            &pp::option::PenaltyOption::penalty_coefficient_relaxing_rate_min);
        bind_constrained(
            cls, "penalty_coefficient_relaxing_rate_max",
            &pp::option::PenaltyOption::penalty_coefficient_relaxing_rate_max);
        bind_constrained(cls, "penalty_coefficient_relaxing_rate_increase_rate",
                         &pp::option::PenaltyOption::
                             penalty_coefficient_relaxing_rate_increase_rate);
        bind_constrained(cls, "penalty_coefficient_relaxing_rate_decrease_rate",
                         &pp::option::PenaltyOption::
                             penalty_coefficient_relaxing_rate_decrease_rate);
        bind_constrained(
            cls, "inner_stagnation_threshold",
            &pp::option::PenaltyOption::inner_stagnation_threshold);
        bind_constrained(
            cls, "outer_stagnation_threshold",
            &pp::option::PenaltyOption::outer_stagnation_threshold);
        cls.def_readwrite(
               "is_enabled_inner_stagnation_breaker",
               &pp::option::PenaltyOption::is_enabled_inner_stagnation_breaker)
            .def_readwrite("is_enabled_group_penalty_coefficient",
                           &pp::option::PenaltyOption::
                               is_enabled_group_penalty_coefficient)
            .def_readwrite("is_enabled_shrink_penalty_coefficient",
                           &pp::option::PenaltyOption::
                               is_enabled_shrink_penalty_coefficient);
    }

    py::class_<pp::option::PreprocessOption>(m, "PreprocessOption")
        .def_readwrite("is_enabled_presolve",
                       &pp::option::PreprocessOption::is_enabled_presolve)
        .def_readwrite("is_enabled_remove_duplicated_constraints",
                       &pp::option::PreprocessOption::
                           is_enabled_remove_duplicated_constraints)
        .def_readwrite("is_enabled_remove_implicit_fixed_variables",
                       &pp::option::PreprocessOption::
                           is_enabled_remove_implicit_fixed_variables)
        .def_readwrite("is_enabled_remove_redundant_set_variables",
                       &pp::option::PreprocessOption::
                           is_enabled_remove_redundant_set_variables)
        .def_readwrite("is_enabled_remove_redundant_set_constraints",
                       &pp::option::PreprocessOption::
                           is_enabled_remove_redundant_set_constraints)
        .def_readwrite("is_enabled_extract_implicit_equality_constraints",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_implicit_equality_constraints)
        .def_readwrite(
            "is_enabled_online_bounding",
            &pp::option::PreprocessOption::is_enabled_online_bounding)
        .def_readwrite(
            "is_enabled_initial_value_correction",
            &pp::option::PreprocessOption::is_enabled_initial_value_correction)
        .def_readwrite("is_enabled_partial_feasible_enumeration",
                       &pp::option::PreprocessOption::
                           is_enabled_partial_feasible_enumeration)
        .def_readwrite("is_enabled_extract_dependent_exclusive_or",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_dependent_exclusive_or)
        .def_readwrite("is_enabled_extract_dependent_exclusive_nor",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_dependent_exclusive_nor)
        .def_readwrite("is_enabled_extract_dependent_inverted_integers",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_dependent_inverted_integers)
        .def_readwrite("is_enabled_extract_dependent_balanced_integers",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_dependent_balanced_integers)
        .def_readwrite("is_enabled_extract_dependent_constant_sum_integers",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_dependent_constant_sum_integers)
        .def_readwrite(
            "is_enabled_extract_dependent_constant_difference_integers",
            &pp::option::PreprocessOption::
                is_enabled_extract_dependent_constant_difference_integers)
        .def_readwrite("is_enabled_extract_dependent_constant_ratio_integers",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_dependent_constant_ratio_integers)
        .def_readwrite("is_enabled_extract_dependent_trinomial_exclusive_nor",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_dependent_trinomial_exclusive_nor)
        .def_readwrite("is_enabled_extract_dependent_all_or_nothing",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_dependent_all_or_nothing)
        .def_readwrite("is_enabled_extract_dependent_intermediate",
                       &pp::option::PreprocessOption::
                           is_enabled_extract_dependent_intermediate)
        .def_readwrite(
            "is_enabled_extract_dependent_using_partial_feasible_enumeration",
            &pp::option::PreprocessOption::
                is_enabled_extract_dependent_using_partial_feasible_enumeration);

    {
        auto cls = py::class_<pp::option::CDCLOption>(m, "CDCLOption");
        cls.def_readwrite("is_enabled", &pp::option::CDCLOption::is_enabled);
        bind_constrained(cls, "iteration_max",
                         &pp::option::CDCLOption::iteration_max);
        bind_constrained(cls, "time_max", &pp::option::CDCLOption::time_max);
        bind_constrained(cls, "log_interval",
                         &pp::option::CDCLOption::log_interval);
        bind_constrained(cls, "conflict_max",
                         &pp::option::CDCLOption::conflict_max);
        cls.def_readwrite("is_enabled_restart",
                          &pp::option::CDCLOption::is_enabled_restart)
            .def_readwrite("restart_mode",
                           &pp::option::CDCLOption::restart_mode);
        bind_constrained(cls, "initial_conflict_limit",
                         &pp::option::CDCLOption::initial_conflict_limit);
        bind_constrained(
            cls, "restart_exponential_increase_rate",
            &pp::option::CDCLOption::restart_exponential_increase_rate);
        bind_constrained(cls, "restart_adaptive_window",
                         &pp::option::CDCLOption::restart_adaptive_window);
        bind_constrained(
            cls, "restart_adaptive_literal_block_distance_ratio_threshold",
            &pp::option::CDCLOption::
                restart_adaptive_literal_block_distance_ratio_threshold);
        cls.def_readwrite(
            "is_enabled_learned_constraint_reduction",
            &pp::option::CDCLOption::is_enabled_learned_constraint_reduction);
        bind_constrained(cls, "learned_constraint_capacity",
                         &pp::option::CDCLOption::learned_constraint_capacity);
        bind_constrained(
            cls, "learned_constraint_reduction_rate",
            &pp::option::CDCLOption::learned_constraint_reduction_rate);
        bind_constrained(cls, "literal_block_distance_protection_threshold",
                         &pp::option::CDCLOption::
                             literal_block_distance_protection_threshold);
        bind_constrained(cls, "variable_activity_decay_rate",
                         &pp::option::CDCLOption::variable_activity_decay_rate);
        bind_constrained(
            cls, "variable_activity_feedback_rate",
            &pp::option::CDCLOption::variable_activity_feedback_rate);
        cls.def_readwrite("is_enabled_phase_saving",
                          &pp::option::CDCLOption::is_enabled_phase_saving)
            .def_readwrite(
                "is_enabled_clause_minimization",
                &pp::option::CDCLOption::is_enabled_clause_minimization);
        bind_constrained(
            cls, "random_variable_selection_rate",
            &pp::option::CDCLOption::random_variable_selection_rate);
        bind_constrained(cls, "initial_activity_noise_ratio",
                         &pp::option::CDCLOption::initial_activity_noise_ratio);
        bind_constrained(
            cls, "initial_phase_perturbation_rate",
            &pp::option::CDCLOption::initial_phase_perturbation_rate);
        cls.def_readwrite(
               "is_enabled_evaluate_full_solutions",
               &pp::option::CDCLOption::is_enabled_evaluate_full_solutions)
            .def_readwrite("is_enabled_pure_slack_variable_relaxation",
                           &pp::option::CDCLOption::
                               is_enabled_pure_slack_variable_relaxation)
            .def_readwrite(
                "is_enabled_dual_bound_constraint",
                &pp::option::CDCLOption::is_enabled_dual_bound_constraint);
    }

    {
        auto cls = py::class_<pp::option::PDLPOption>(m, "PDLPOption");
        cls.def_readwrite("is_enabled", &pp::option::PDLPOption::is_enabled)
            .def_readwrite("target", &pp::option::PDLPOption::target);
        bind_constrained(cls, "iteration_max",
                         &pp::option::PDLPOption::iteration_max);
        bind_constrained(cls, "time_max", &pp::option::PDLPOption::time_max);
        bind_constrained(cls, "tolerance", &pp::option::PDLPOption::tolerance);
        bind_constrained(cls, "step_size_extend_exponent",
                         &pp::option::PDLPOption::step_size_extend_exponent);
        bind_constrained(cls, "step_size_reduce_exponent",
                         &pp::option::PDLPOption::step_size_reduce_exponent);
        bind_constrained(cls, "restart_threshold_sufficient",
                         &pp::option::PDLPOption::restart_threshold_sufficient);
        bind_constrained(cls, "restart_threshold_necessary",
                         &pp::option::PDLPOption::restart_threshold_necessary);
        bind_constrained(cls, "restart_threshold_artificial",
                         &pp::option::PDLPOption::restart_threshold_artificial);
        bind_constrained(cls, "restart_check_interval",
                         &pp::option::PDLPOption::restart_check_interval);
        bind_constrained(cls, "convergence_check_interval",
                         &pp::option::PDLPOption::convergence_check_interval);
        bind_constrained(cls, "number_of_ruiz_scaling",
                         &pp::option::PDLPOption::number_of_ruiz_scaling);
        cls.def_readwrite(
            "is_enabled_pock_chambolle_scaling",
            &pp::option::PDLPOption::is_enabled_pock_chambolle_scaling);
        bind_constrained(cls, "log_interval",
                         &pp::option::PDLPOption::log_interval);
    }

    {
        auto cls =
            py::class_<pp::option::LagrangeDualOption>(m, "LagrangeDualOption");
        cls.def_readwrite("is_enabled",
                          &pp::option::LagrangeDualOption::is_enabled);
        bind_constrained(cls, "iteration_max",
                         &pp::option::LagrangeDualOption::iteration_max);
        bind_constrained(cls, "time_max",
                         &pp::option::LagrangeDualOption::time_max);
        bind_constrained(
            cls, "step_size_extend_rate",
            &pp::option::LagrangeDualOption::step_size_extend_rate);
        bind_constrained(
            cls, "step_size_reduce_rate",
            &pp::option::LagrangeDualOption::step_size_reduce_rate);
        bind_constrained(cls, "tolerance",
                         &pp::option::LagrangeDualOption::tolerance);
        bind_constrained(cls, "queue_size",
                         &pp::option::LagrangeDualOption::queue_size);
        bind_constrained(cls, "log_interval",
                         &pp::option::LagrangeDualOption::log_interval);
    }

    {
        auto cls =
            py::class_<pp::option::LocalSearchOption>(m, "LocalSearchOption");
        cls.def_readwrite("is_enabled",
                          &pp::option::LocalSearchOption::is_enabled);
        bind_constrained(cls, "iteration_max",
                         &pp::option::LocalSearchOption::iteration_max);
        bind_constrained(cls, "time_max",
                         &pp::option::LocalSearchOption::time_max);
        bind_constrained(cls, "log_interval",
                         &pp::option::LocalSearchOption::log_interval);
    }

    {
        auto cls = py::class_<pp::option::EvaluationCacheOption>(
            m, "EvaluationCacheOption");
        cls.def_readwrite("is_enabled",
                          &pp::option::EvaluationCacheOption::is_enabled);
        bind_constrained(cls, "max_edge_count",
                         &pp::option::EvaluationCacheOption::max_edge_count);
        bind_constrained(
            cls, "survival_rate_threshold",
            &pp::option::EvaluationCacheOption::survival_rate_threshold);
        bind_constrained(
            cls, "screening_rate_threshold",
            &pp::option::EvaluationCacheOption::screening_rate_threshold);
        bind_constrained(
            cls, "dense_variable_rate_threshold",
            &pp::option::EvaluationCacheOption::dense_variable_rate_threshold);
    }

    py::class_<pp::option::Option>(
        m, "Option",
        "Solver options container (mirrors printemps::option::Option).")
        .def(py::init<>())
        .def(py::init<const std::string &>(), py::arg("json_path"))
        .def("__repr__",
             [](const pp::option::Option &self) {
                 return "<printemps.Option time_max=" +
                        std::to_string(self.general.time_max.value()) +
                        " seed=" + std::to_string(self.general.seed.value()) +
                        ">";
             })
        .def("initialize", &pp::option::Option::initialize)
        .def("print", &pp::option::Option::print)
        .def("setup",
             py::overload_cast<const std::string &>(&pp::option::Option::setup),
             py::arg("json_path"))
        .def_readwrite("general", &pp::option::Option::general)
        .def_readwrite("penalty", &pp::option::Option::penalty)
        .def_readwrite("parallel", &pp::option::Option::parallel)
        .def_readwrite("preprocess", &pp::option::Option::preprocess)
        .def_readwrite("neighborhood", &pp::option::Option::neighborhood)
        .def_readwrite("output", &pp::option::Option::output)
        .def_readwrite("cdcl", &pp::option::Option::cdcl)
        .def_readwrite("pdlp", &pp::option::Option::pdlp)
        .def_readwrite("lagrange_dual", &pp::option::Option::lagrange_dual)
        .def_readwrite("local_search", &pp::option::Option::local_search)
        .def_readwrite("tabu_search", &pp::option::Option::tabu_search)
        .def_readwrite("evaluation_cache",
                       &pp::option::Option::evaluation_cache);

    // ----- NamedSolution / Status / Result -------------------------------
    py::class_<NamedSol>(m, "NamedSolution",
                         "Named solution returned by Result.solution.")
        .def("__repr__",
             [](const NamedSol &self) {
                 return "<printemps.NamedSolution status=" +
                        pp::solver::TerminationStatusInverseMap.at(
                            self.termination_status()) +
                        " objective=" + std::to_string(self.objective()) +
                        " violation=" + std::to_string(self.total_violation()) +
                        ">";
             })
        .def("name", &NamedSol::name)
        .def("number_of_variables", &NamedSol::number_of_variables)
        .def("number_of_constraints", &NamedSol::number_of_constraints)
        .def("objective", &NamedSol::objective)
        .def("total_violation", &NamedSol::total_violation)
        .def("is_feasible", &NamedSol::is_feasible)
        .def("termination_status", &NamedSol::termination_status)
        .def("is_proven_infeasible", &NamedSol::is_proven_infeasible)
        .def("variables",
             py::overload_cast<const std::string &>(&NamedSol::variables,
                                                    py::const_),
             py::arg("name"), py::return_value_policy::reference_internal)
        .def("expressions",
             py::overload_cast<const std::string &>(&NamedSol::expressions,
                                                    py::const_),
             py::arg("name"), py::return_value_policy::reference_internal)
        .def("constraints",
             py::overload_cast<const std::string &>(&NamedSol::constraints,
                                                    py::const_),
             py::arg("name"), py::return_value_policy::reference_internal)
        .def("violations",
             py::overload_cast<const std::string &>(&NamedSol::violations,
                                                    py::const_),
             py::arg("name"), py::return_value_policy::reference_internal)
        .def("print_variable_values", &NamedSol::print_variable_values)
        .def("print_expression_values", &NamedSol::print_expression_values)
        .def("print_constraint_values", &NamedSol::print_constraint_values)
        .def("print_violation_values", &NamedSol::print_violation_values)
        .def("write_json_by_name", &NamedSol::write_json_by_name,
             py::arg("path"))
        .def("write_json_by_array", &NamedSol::write_json_by_array,
             py::arg("path"))
        .def("write_solution", &NamedSol::write_solution, py::arg("path"));

    py::class_<SparseSol>(m, "SparseSolution")
        .def_readonly("objective", &SparseSol::objective)
        .def_readonly("total_violation", &SparseSol::total_violation)
        .def_readonly("global_augmented_objective",
                      &SparseSol::global_augmented_objective)
        .def_readonly("is_feasible", &SparseSol::is_feasible)
        .def_readonly("variables", &SparseSol::variables)
        .def("distance", &SparseSol::distance, py::arg("solution"));

    py::class_<SolArchive>(m, "SolutionArchive")
        .def("size", &SolArchive::size)
        .def("__len__", &SolArchive::size)
        .def("max_size", &SolArchive::max_size)
        .def("sort_mode", &SolArchive::sort_mode)
        .def("name", &SolArchive::name)
        .def("number_of_variables", &SolArchive::number_of_variables)
        .def("number_of_constraints", &SolArchive::number_of_constraints)
        .def("solutions", &SolArchive::solutions,
             py::return_value_policy::reference_internal)
        .def("has_feasible_solution", &SolArchive::has_feasible_solution)
        .def("write_solutions_json", &SolArchive::write_solutions_json,
             py::arg("path"));

    py::class_<Status>(m, "Status",
                       "Solver execution statistics and termination status.")
        .def("__repr__",
             [](const Status &self) {
                 return "<printemps.Status status=" +
                        pp::solver::TerminationStatusInverseMap.at(
                            self.termination_status) +
                        " objective=" + std::to_string(self.objective) +
                        " elapsed_time=" + std::to_string(self.elapsed_time) +
                        ">";
             })
        .def_readonly("name", &Status::name)
        .def_readonly("start_date_time", &Status::start_date_time)
        .def_readonly("finish_date_time", &Status::finish_date_time)
        .def_readonly("objective", &Status::objective)
        .def_readonly("total_violation", &Status::total_violation)
        .def_readonly("is_found_feasible_solution",
                      &Status::is_found_feasible_solution)
        .def_readonly("termination_status", &Status::termination_status)
        .def_property_readonly("is_proven_infeasible",
                               &Status::is_proven_infeasible)
        .def_readonly("elapsed_time", &Status::elapsed_time)
        .def_readonly("number_of_variables", &Status::number_of_variables)
        .def_readonly("number_of_constraints", &Status::number_of_constraints)
        .def_readonly("number_of_pdlp_runs", &Status::number_of_pdlp_runs)
        .def_readonly("number_of_cdcl_runs", &Status::number_of_cdcl_runs)
        .def_readonly("number_of_lagrange_dual_runs",
                      &Status::number_of_lagrange_dual_runs)
        .def_readonly("number_of_local_search_runs",
                      &Status::number_of_local_search_runs)
        .def_readonly("number_of_tabu_search_runs",
                      &Status::number_of_tabu_search_runs)
        .def_readonly("number_of_pdlp_iterations",
                      &Status::number_of_pdlp_iterations)
        .def_readonly("number_of_cdcl_iterations",
                      &Status::number_of_cdcl_iterations)
        .def_readonly("number_of_lagrange_dual_iterations",
                      &Status::number_of_lagrange_dual_iterations)
        .def_readonly("number_of_local_search_iterations",
                      &Status::number_of_local_search_iterations)
        .def_readonly("number_of_tabu_search_iterations",
                      &Status::number_of_tabu_search_iterations)
        .def_readonly("number_of_tabu_search_loops",
                      &Status::number_of_tabu_search_loops)
        .def_readonly("number_of_evaluated_moves",
                      &Status::number_of_evaluated_moves)
        .def_readonly("averaged_inner_iteration_speed",
                      &Status::averaged_inner_iteration_speed)
        .def_readonly("averaged_move_evaluation_speed",
                      &Status::averaged_move_evaluation_speed)
        .def_readonly("averaged_number_of_threads_move_evaluation",
                      &Status::averaged_number_of_threads_move_evaluation)
        .def_readonly("evaluation_cache_hits", &Status::evaluation_cache_hits)
        .def_readonly("evaluation_cache_misses",
                      &Status::evaluation_cache_misses)
        .def_readonly("evaluation_cache_hit_rate",
                      &Status::evaluation_cache_hit_rate)
        .def("write_json_by_name", &Status::write_json_by_name, py::arg("path"))
        .def("write_json_by_array", &Status::write_json_by_array,
             py::arg("path"));

    py::class_<Result>(m, "Result",
                       "Optimization result containing solution, status, and "
                       "feasible archive.")
        .def("__repr__",
             [](const Result &self) {
                 return "<printemps.Result status=" +
                        pp::solver::TerminationStatusInverseMap.at(
                            self.status.termination_status) +
                        " objective=" +
                        std::to_string(self.solution.objective()) +
                        " feasible=" +
                        (self.solution.is_feasible() ? "True" : "False") + ">";
             })
        .def_readonly("solution", &Result::solution)
        .def_readonly("status", &Result::status)
        .def_readonly("feasible_solution_archive",
                      &Result::feasible_solution_archive);

    // ----- solve() --------------------------------------------------------
    m.def(
        "solve",
        [](Model *model, const pp::option::Option *option) {
            py::gil_scoped_release release;
            if (option == nullptr) {
                return pp::solver::solve(model);
            }
            return pp::solver::solve(model, *option);
        },
        py::arg("model"), py::arg("option") = nullptr, py::keep_alive<0, 1>(),
        "Solve the given model. Returns a Result containing the named "
        "solution and solver status.");

    // ----- Standalone executable wrapper ---------------------------------
    // A small Python-side wrapper class that owns the argv strings and
    // delegates to pp::standalone::Standalone(argc, argv).run().
    py::class_<pp::standalone::Standalone>(m, "Standalone")
        .def(py::init([](const std::vector<std::string> &argv) {
                 // Build a stable char* array from the strings. Standalone
                 // copies what it needs into m_argparser during setup(), so
                 // these temporary buffers only need to outlive the ctor.
                 std::vector<std::vector<char>> argv_storage;
                 std::vector<char *>            argv_ptrs;
                 argv_storage.reserve(argv.size());
                 argv_ptrs.reserve(argv.size() + 1);
                 for (const auto &s : argv) {
                     argv_storage.emplace_back(s.begin(), s.end());
                     argv_storage.back().push_back('\0');
                     argv_ptrs.push_back(argv_storage.back().data());
                 }
                 argv_ptrs.push_back(nullptr);
                 return std::make_unique<pp::standalone::Standalone>(
                     static_cast<int>(argv.size()),
                     const_cast<const char **>(argv_ptrs.data()));
             }),
             py::arg("argv"))
        .def("run", [](pp::standalone::Standalone &self) {
            py::gil_scoped_release release;
            return self.run();
        });
}
/*****************************************************************************/
// END
/*****************************************************************************/
