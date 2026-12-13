#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Profile-Guided Optimization (PGO) build script for Printemps standalone application.

Workflow:
  1. Download (or reuse cached) MIPLIB 2017 benchmark instances covering small to
     very large problem sizes and 100% of variable/constraint/neighborhood types
     present in the MIPLIB 2017 pure-IP benchmark set.
  2. Configure and build an instrumented binary (PGO_MODE=GENERATE).
  3. Run the instrumented binary across all selected instances with all major
     algorithms enabled (PDLP, LagrangeDual, CDCL, LocalSearch, TabuSearch) and
     all three verbose levels (Minimal, Outer, Full) to collect profile data.
  4. Merge profile data (for Clang) and rebuild with PGO optimizations enabled
     (PGO_MODE=USE) into the standard application build directory.
"""

import argparse
import gzip
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.request
from pathlib import Path
from typing import Dict, List, Optional, Tuple


MIPLIB_BASE_URL = "https://miplib.zib.de/WebData/instances"

# Selected MIPLIB 2017 pure-IP benchmark instances (6 large instances):
# Includes academictimetablesmall + 5 large instances chosen to cover 100%
# (28/28) of the variable/constraint/neighborhood types present across all 53
# large pure-IP MIPLIB 2017 Benchmark instances while exercising high-throughput
# search and OpenMP parallel evaluation loops.
PGO_INSTANCES: List[Tuple[str, str]] = [
    (
        "academictimetablesmall",
        "Large (V=29k, C=23.3k, NZ=268k): Bin Packing, Cardinality, Equation Knapsack, Invariant Knapsack, Knapsack, Precedence, Set Packing, Soft Selection, Variable Bound, Selection, Dependent Binary",
    ),
    (
        "brazil3",
        "Large (V=24k, C=14.6k, NZ=133k): Binary Flow, Min-Max, Multiple Covering, Set Covering, Set Partitioning, Trinomial XNOR, Integer, Dependent Integer",
    ),
    (
        "lectsched-5-obj",
        "Large (V=22k, C=38.9k, NZ=240k): Integer Knapsack, Max-Min, high iteration throughput",
    ),
    (
        "cryptanalysiskb128n5obj16",
        "Large (V=49k, C=98.0k, NZ=293k): Aggregation, large constraint count, heavy CDCL & TabuSearch",
    ),
    (
        "proteindesign121hz512p9",
        "Very Large (V=159k, C=301, NZ=629k): Intermediate, 159k variables, very high move evaluation throughput",
    ),
    (
        "bab2",
        "Very Large (V=148k, C=17.2k, NZ=2.03M): GF(2), Set Partitioning, Trinomial XNOR, large OpenMP parallel loops",
    ),
]


def detect_compiler_family(cxx: str) -> str:
    """Return 'clang' or 'gnu' based on compiler version output."""
    try:
        out = subprocess.check_output(
            [cxx, "--version"], stderr=subprocess.STDOUT, text=True
        )
    except Exception as exc:
        raise RuntimeError(f"Failed to invoke C++ compiler '{cxx}': {exc}") from exc

    lower = out.lower()
    if "clang" in lower:
        return "clang"
    return "gnu"


def find_llvm_profdata() -> List[str]:
    """Locate llvm-profdata executable (supporting macOS xcrun fallback)."""
    direct = shutil.which("llvm-profdata")
    if direct:
        return [direct]
    if shutil.which("xcrun"):
        try:
            subprocess.check_call(
                ["xcrun", "--find", "llvm-profdata"],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
            )
            return ["xcrun", "llvm-profdata"]
        except subprocess.CalledProcessError:
            pass
    raise RuntimeError(
        "llvm-profdata not found. Install LLVM tools or Xcode Command Line Tools to use PGO with Clang."
    )


def ensure_instance(
    name: str,
    cache_dir: Path,
    local_search_dir: Optional[Path] = None,
) -> Path:
    """Return path to <name>.mps, reusing local/cached copy or downloading from MIPLIB."""
    if local_search_dir is not None:
        local_mps = local_search_dir / f"{name}.mps"
        if local_mps.is_file():
            return local_mps

    cache_dir.mkdir(parents=True, exist_ok=True)
    mps_path = cache_dir / f"{name}.mps"
    if mps_path.is_file() and mps_path.stat().st_size > 0:
        return mps_path

    url = f"{MIPLIB_BASE_URL}/{name}.mps.gz"
    gz_path = cache_dir / f"{name}.mps.gz.tmp"
    tmp_mps_path = cache_dir / f"{name}.mps.tmp"

    print(f"[PGO] Downloading {name} from {url} ...", flush=True)
    try:
        req = urllib.request.Request(
            url, headers={"User-Agent": "printemps-pgo-builder/1.0"}
        )
        with urllib.request.urlopen(req, timeout=120) as resp, open(gz_path, "wb") as f:
            shutil.copyfileobj(resp, f)

        with gzip.open(gz_path, "rb") as f_in, open(tmp_mps_path, "wb") as f_out:
            shutil.copyfileobj(f_in, f_out)

        tmp_mps_path.replace(mps_path)
    except Exception as exc:
        raise RuntimeError(
            f"Failed to download/extract '{name}' from {url}: {exc}\n"
            f"Tip: If you are offline, set PGO_INSTANCE_DIR=/path/to/MIPLIB2017_Benchmark"
        ) from exc
    finally:
        for p in (gz_path, tmp_mps_path):
            if p.exists():
                p.unlink()

    return mps_path


def make_option_dict(total_time: float, verbose: str) -> Dict:
    """Build Printemps JSON option dict enabling all major algorithms with balanced phase budgets."""
    # Allocate up to 20% of total_time (capped at 5s) to each pre-TabuSearch phase
    # so PDLP, LagrangeDual, CDCL, LocalSearch, and TabuSearch all get profiled.
    phase_time = max(0.2, min(total_time * 0.2, 5.0))
    return {
        "general": {
            "time_max": float(total_time),
            "seed": 1,
        },
        "output": {
            "verbose": verbose,
        },
        "pdlp": {
            "is_enabled": True,
            "time_max": float(phase_time),
        },
        "lagrange_dual": {
            "is_enabled": True,
            "time_max": float(phase_time),
        },
        "cdcl": {
            "is_enabled": True,
            "time_max": float(phase_time),
        },
        "local_search": {
            "is_enabled": True,
            "time_max": float(phase_time),
        },
        "tabu_search": {
            "is_enabled": True,
            "outer_iteration_max": -1,
        },
    }


def cmake_build(
    top_dir: Path,
    build_dir: Path,
    config: str,
    cc: str,
    cxx: str,
    cpu_arch: str,
    static: str,
    jobs: str,
    pgo_mode: str,
    profile_dir: Path,
) -> Path:
    """Configure and cleanly build the standalone application for the given PGO_MODE."""
    build_dir.mkdir(parents=True, exist_ok=True)

    configure_cmd = [
        "cmake",
        f"-DCMAKE_BUILD_TYPE={config}",
        f"-DCMAKE_CXX_COMPILER={cxx}",
        f"-DCMAKE_C_COMPILER={cc}",
        f"-DCPU_ARCH={cpu_arch}",
        f"-DTOP_DIR={top_dir}",
        f"-DLINK_STATIC={static}",
        f"-DPGO_MODE={pgo_mode}",
        f"-DPGO_PROFILE_DIR={profile_dir}",
        str(top_dir / "cmake" / "application"),
    ]

    print(f"\n[PGO] === CMake configure (PGO_MODE={pgo_mode}) ===", flush=True)
    subprocess.check_call(configure_cmd, cwd=build_dir)

    build_cmd = ["cmake", "--build", str(build_dir), "--clean-first"]
    if jobs and jobs not in ("max", "all"):
        build_cmd += ["--parallel", str(jobs)]
    else:
        build_cmd += ["--parallel"]

    print(f"[PGO] === Building application (PGO_MODE={pgo_mode}) ===", flush=True)
    subprocess.check_call(build_cmd, cwd=build_dir)

    binary = build_dir / "printemps"
    if not binary.is_file():
        raise RuntimeError(f"Expected binary not found at {binary}")
    return binary


def run_profile_workload(
    binary: Path,
    instance_paths: List[Tuple[str, Path]],
    verbose_levels: List[str],
    time_limit: float,
    compiler_family: str,
    profile_dir: Path,
) -> None:
    """Execute the instrumented binary across all instances and verbose patterns."""
    total_runs = len(instance_paths) * len(verbose_levels)
    idx_width = len(str(total_runs))
    name_width = max(len(name) for name, _ in instance_paths)
    verbose_width = max(len(v) for v in verbose_levels)
    run_idx = 0

    print(
        f"\n[PGO] === Collecting profile data ({total_runs} runs) ===",
        flush=True,
    )

    env = os.environ.copy()
    if compiler_family == "clang":
        env["LLVM_PROFILE_FILE"] = str(profile_dir / "default_%p_%m.profraw")

    for name, mps_path in instance_paths:
        for verbose in verbose_levels:
            run_idx += 1
            opt_dict = make_option_dict(time_limit, verbose)

            work_dir = Path(tempfile.mkdtemp(prefix=f"pgo_run_{name}_"))
            try:
                opt_file = work_dir / "option.json"
                with open(opt_file, "w", encoding="utf-8") as f:
                    json.dump(opt_dict, f, indent=2)

                t0 = time.monotonic()
                # Generous safety timeout for presolve + instrumented overhead
                hard_timeout = max(60.0, time_limit * 4.0 + 30.0)
                proc = subprocess.run(
                    [str(binary), str(mps_path), "-p", str(opt_file)],
                    cwd=work_dir,
                    env=env,
                    stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL,
                    timeout=hard_timeout,
                )
                elapsed = time.monotonic() - t0

                iters_str = ""
                status_file = work_dir / "status.json"
                if status_file.is_file():
                    try:
                        with open(status_file, "r", encoding="utf-8") as f:
                            st = json.load(f)
                        moves = st.get("number_of_evaluated_moves", 0) or 0
                        ls_i = st.get("number_of_local_search_iterations", 0) or 0
                        ts_i = st.get("number_of_tabu_search_iterations", 0) or 0
                        iters_str = f" | iters={ls_i + ts_i:,} moves={moves:,}"
                    except Exception:
                        pass

                status_tag = "OK" if proc.returncode == 0 else f"RC={proc.returncode}"
                print(
                    f"[PGO] [{run_idx:{idx_width}d}/{total_runs:{idx_width}d}] "
                    f"{name:<{name_width}} "
                    f"verbose={verbose:<{verbose_width}} limit={time_limit:4.1f}s "
                    f"wall={elapsed:5.1f}s [{status_tag}]{iters_str}",
                    flush=True,
                )
            except subprocess.TimeoutExpired:
                print(
                    f"[PGO] [{run_idx:{idx_width}d}/{total_runs:{idx_width}d}] "
                    f"{name:<{name_width}} "
                    f"verbose={verbose:<{verbose_width}} TIMEOUT (>{hard_timeout:.0f}s) - continuing",
                    flush=True,
                )
            finally:
                shutil.rmtree(work_dir, ignore_errors=True)


def finalize_profiles(compiler_family: str, profile_dir: Path) -> None:
    """Verify collected profile data and merge .profraw files for Clang."""
    if compiler_family == "clang":
        profraw_files = sorted(profile_dir.glob("*.profraw"))
        if not profraw_files:
            raise RuntimeError(
                f"No .profraw files were generated in {profile_dir}."
            )
        merged = profile_dir / "merged.profdata"
        profdata_cmd = find_llvm_profdata() + [
            "merge",
            "-output",
            str(merged),
            *[str(p) for p in profraw_files],
        ]
        print(
            f"\n[PGO] Merging {len(profraw_files)} .profraw files -> {merged}",
            flush=True,
        )
        subprocess.check_call(profdata_cmd)
    else:
        gcda_files = list(profile_dir.rglob("*.gcda"))
        if not gcda_files:
            raise RuntimeError(
                f"No .gcda profile files were generated in {profile_dir}."
            )
        print(
            f"\n[PGO] Collected {len(gcda_files)} .gcda profile file(s) in {profile_dir}",
            flush=True,
        )


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Build Printemps standalone application with Profile-Guided Optimization (PGO)."
    )
    parser.add_argument("--top-dir", type=Path, required=True)
    parser.add_argument("--config", default="Release")
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--cpu-arch", default="native")
    parser.add_argument("--static", default="OFF")
    parser.add_argument("--jobs", default="4")
    parser.add_argument(
        "--instance-dir",
        type=Path,
        default=None,
        help="Optional local directory containing MIPLIB 2017 .mps files (overrides download).",
    )
    parser.add_argument(
        "--time-limit",
        type=float,
        default=30.0,
        help="Time limit (seconds) per run for each verbose level (Minimal, Outer, Full) (default: 30.0).",
    )
    parser.add_argument(
        "--list-instances",
        action="store_true",
        help="Print the embedded MIPLIB 2017 PGO instance list and exit.",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()

    name_width = max(len(name) for name, _ in PGO_INSTANCES)
    idx_width = len(str(len(PGO_INSTANCES)))

    if args.list_instances:
        print("Embedded MIPLIB 2017 PGO training instances:")
        for idx, (name, desc) in enumerate(PGO_INSTANCES, 1):
            print(f"  {idx:{idx_width}d}. {name:<{name_width}} — {desc}")
        return 0

    top_dir = args.top_dir.resolve()
    build_dir = top_dir / "build" / "application" / args.config
    pgo_root = top_dir / "build" / "pgo"
    instance_cache_dir = pgo_root / "instances"
    profile_dir = pgo_root / "profile"

    local_search_dir = args.instance_dir
    if local_search_dir is None and os.environ.get("PGO_INSTANCE_DIR"):
        local_search_dir = Path(os.environ["PGO_INSTANCE_DIR"])

    compiler_family = detect_compiler_family(args.cxx)
    verbose_levels = ["Minimal", "Outer", "Full"]

    print("==============================================================================")
    print("Printemps Profile-Guided Optimization (PGO) Build")
    print("==============================================================================")
    print(f"  Compiler       : {args.cxx} (family={compiler_family})")
    print(f"  Config / Arch  : {args.config} / CPU_ARCH={args.cpu_arch}")
    print(f"  Instances      : {len(PGO_INSTANCES)} MIPLIB 2017 instances")
    print(
        f"  Time limit     : {args.time_limit:.1f}s/run x {len(verbose_levels)} verbose levels "
        f"({', '.join(verbose_levels)})"
    )
    print(f"  Profile dir    : {profile_dir}")
    print(f"  Output binary  : {build_dir / 'printemps'}")
    print("==============================================================================", flush=True)

    # 1. Prepare instances
    print("\n[PGO] === Preparing MIPLIB 2017 training instances ===", flush=True)
    instance_paths: List[Tuple[str, Path]] = []
    for name, desc in PGO_INSTANCES:
        path = ensure_instance(name, instance_cache_dir, local_search_dir)
        print(f"  - {name:<{name_width}} : {path}", flush=True)
        instance_paths.append((name, path))

    # Clean stale profile data from previous PGO runs
    if profile_dir.exists():
        shutil.rmtree(profile_dir)
    profile_dir.mkdir(parents=True, exist_ok=True)

    t_start = time.monotonic()

    # 2. Build instrumented binary (PGO_MODE=GENERATE)
    binary = cmake_build(
        top_dir=top_dir,
        build_dir=build_dir,
        config=args.config,
        cc=args.cc,
        cxx=args.cxx,
        cpu_arch=args.cpu_arch,
        static=args.static,
        jobs=args.jobs,
        pgo_mode="GENERATE",
        profile_dir=profile_dir,
    )

    # 3. Run training workload to collect profile data
    run_profile_workload(
        binary=binary,
        instance_paths=instance_paths,
        verbose_levels=verbose_levels,
        time_limit=args.time_limit,
        compiler_family=compiler_family,
        profile_dir=profile_dir,
    )

    # 4. Verify / merge profile data
    finalize_profiles(compiler_family, profile_dir)

    # 5. Rebuild optimized binary (PGO_MODE=USE)
    final_binary = cmake_build(
        top_dir=top_dir,
        build_dir=build_dir,
        config=args.config,
        cc=args.cc,
        cxx=args.cxx,
        cpu_arch=args.cpu_arch,
        static=args.static,
        jobs=args.jobs,
        pgo_mode="USE",
        profile_dir=profile_dir,
    )

    total_elapsed = time.monotonic() - t_start
    print("\n==============================================================================")
    print(f"[PGO] Done in {total_elapsed:.1f}s!")
    print(f"[PGO] PGO-optimized binary: {final_binary}")
    print("==============================================================================", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
