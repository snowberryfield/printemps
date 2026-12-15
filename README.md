# PRINTEMPS
[![C++ Tests](https://github.com/snowberryfield/printemps/actions/workflows/cpp-tests.yml/badge.svg)](https://github.com/snowberryfield/printemps/actions/workflows/cpp-tests.yml)
[![Python Tests](https://github.com/snowberryfield/printemps/actions/workflows/python-tests.yml/badge.svg)](https://github.com/snowberryfield/printemps/actions/workflows/python-tests.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

__PRINTEMPS__ (PoRtable INTEger Mathematical Programming Solver) is a C++ heuristic modeler/solver library for general integer linear optimization problems. PRINTEMPS emphasizes the following aspects:
- __Portability.__ It is implemented as a header-only library which does not depend on any other proprietary or open-source libraries. Users can integrate it into their own codes by just copying the necessary files.

- __Intuitiveness in modeling.__ It provides an intuitive modeling environment to define an optimization model as program code. Users can define constraint and objective functions using arithmetic operations on decision variables.

- __Automatic neighborhood detection.__ It automatically detects special structures in constraints and selects appropriate neighborhood move generators.

- __Multi-phase solver pipeline.__ It combines presolve, dual-bound relaxation (PDLP / Lagrange dual), CDCL conflict-driven search, local search, and tabu search, with configurable algorithm execution order.

Please refer to the [project page](https://snowberryfield.github.io/printemps/) for details.

## Quick Start

### C++ Header-Only Library
Include `printemps.h` with C++17 (and optionally OpenMP):
```bash
g++ -std=c++17 -O3 -I./printemps [-fopenmp] example/knapsack.cpp -o knapsack
```
*(Omit `-fopenmp` when compiling with Apple Clang on macOS, or use Homebrew GCC for OpenMP support.)*

### Standalone Solver
Build the standalone CLI solver with `make`:
```bash
make application
./build/application/Release/printemps path/to/instance.mps
```
Supported input formats: **MPS** (`.mps`), **LP** (`.lp`), **OPB / WBO / PB** (`.opb`, `.wbo`, `.pb`), and **WCNF** (`.wcnf`).

### Python Bindings
Python bindings (built with `pybind11`) are available under [`python/`](python/README.md):
```bash
pip install ./python
```

#### Citation
```
@ARTICLE{10418217,
  author={Koguma, Yuji},
  journal={IEEE Access}, 
  title={Tabu Search-Based Heuristic Solver for General Integer Linear Programming Problems}, 
  year={2024},
  volume={12},
  number={},
  pages={19059-19076},
  doi={10.1109/ACCESS.2024.3361323}}
```

## Contributors
- Yuji Koguma ([@snowberryfield](https://github.com/snowberryfield))
- Masahiro Sakai ([@msakai](https://github.com/msakai))