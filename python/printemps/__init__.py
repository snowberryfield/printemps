"""Python bindings for printemps, an integer linear programming solver."""

from __future__ import annotations

from importlib.metadata import (
    PackageNotFoundError as _PackageNotFoundError,
    version as _pkg_version,
)

from . import _printemps
from ._printemps import (
    AlgorithmType,
    CDCLOption,
    CDCLRestartMode,
    ChainMoveReduceMode,
    Constraint,
    ConstraintProxy,
    DoubleValueProxy,
    EvaluationCacheOption,
    Expression,
    ExpressionProxy,
    GeneralOption,
    ImprovabilityScreeningMode,
    IntValueProxy,
    IPModel,
    LagrangeDualOption,
    LocalSearchOption,
    NamedSolution,
    NeighborhoodOption,
    Option,
    OutputOption,
    ParallelOption,
    PDLPOption,
    PDLPTarget,
    PenaltyOption,
    PreprocessOption,
    Range,
    Result,
    SelectionMode,
    SolutionArchive,
    SortMode,
    SparseSolution,
    Standalone,
    Status,
    TabuMode,
    TabuSearchOption,
    TabuSearchRestartMode,
    TerminationStatus,
    Variable,
    VariableProxy,
    Verbose,
    solve,
)

try:
    __version__ = _pkg_version("printemps")
except _PackageNotFoundError:  # pragma: no cover
    __version__ = _printemps.__version__

# Convenience alias mirroring printemps::model_component::Range::All.
ALL = Range.All

__all__ = [
    "ALL",
    "__version__",
    "AlgorithmType",
    "CDCLOption",
    "CDCLRestartMode",
    "ChainMoveReduceMode",
    "Constraint",
    "ConstraintProxy",
    "DoubleValueProxy",
    "EvaluationCacheOption",
    "Expression",
    "ExpressionProxy",
    "GeneralOption",
    "ImprovabilityScreeningMode",
    "IntValueProxy",
    "IPModel",
    "LagrangeDualOption",
    "LocalSearchOption",
    "NamedSolution",
    "NeighborhoodOption",
    "Option",
    "OutputOption",
    "ParallelOption",
    "PDLPOption",
    "PDLPTarget",
    "PenaltyOption",
    "PreprocessOption",
    "Range",
    "Result",
    "SelectionMode",
    "SolutionArchive",
    "SortMode",
    "SparseSolution",
    "Standalone",
    "Status",
    "TabuMode",
    "TabuSearchOption",
    "TabuSearchRestartMode",
    "TerminationStatus",
    "Variable",
    "VariableProxy",
    "Verbose",
    "solve",
]

del annotations
