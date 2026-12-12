# -*- coding: utf-8 -*-
#######################################################################################################################
# Copyright (c) 2020-2026 Yuji KOGUMA
# Released under the MIT license
# https://opensource.org/licenses/mit-license.php
#######################################################################################################################

import argparse
import csv
import json
import subprocess
import numpy as np


#######################################################################################################################
def _to_float_or_nan(value) -> float:
    if value is None or value == "N/A":
        return np.nan
    return float(value)


#######################################################################################################################
def run_batch(executable: str, mps_list: list, option_file_name: str) -> list:
    results = []
    index = 0
    print("-----+-------------+----------+-------------+-------------+-----------+--------")
    print(" no. | name        | feasible |   objective |  known best | violation | time[s]")
    print("-----+-------------+----------+-------------+-------------+-----------+--------")

    for mps in mps_list:
        commands = [executable, mps]
        if option_file_name:
            commands.append("-p")
            commands.append(option_file_name)
        subprocess.run(commands, check=True)

        with open("status.json", "r") as f:
            status = json.load(f)

        with open("incumbent.json", "r") as f:
            incumbent = json.load(f)

        result = {
            "instance": {
                "name": status["name"],
                "number_of_variables": status["number_of_variables"],
                "number_of_constraints": status["number_of_constraints"],
            },
            "computed": {
                "termination_status": status.get("termination_status", ""),
                "is_found_feasible_solution": status["is_found_feasible_solution"],
                "objective": incumbent["objective"],
                "total_violation": incumbent["total_violation"],
                "elapsed_time": status["elapsed_time"],
                "number_of_pdlp_iterations": status.get("number_of_pdlp_iterations", 0),
                "number_of_cdcl_iterations": status.get("number_of_cdcl_iterations", 0),
                "number_of_lagrange_dual_iterations": status["number_of_lagrange_dual_iterations"],
                "number_of_local_search_iterations": status["number_of_local_search_iterations"],
                "number_of_tabu_search_iterations": status["number_of_tabu_search_iterations"],
                "number_of_tabu_search_loops": status["number_of_tabu_search_loops"],
            },
        }
        results.append(result)
        if result["computed"]["is_found_feasible_solution"] is None:
            feasible_str = "N/A"
        elif result["computed"]["termination_status"] == "OPTIMAL":
            feasible_str = "Optimal"
        elif result["computed"]["termination_status"] == "INFEASIBLE":
            feasible_str = "Infeas."
        elif result["computed"]["is_found_feasible_solution"]:
            feasible_str = "Yes"
        else:
            feasible_str = "No"

        print(
            " {0:03d} | {1:11s} | {2:8s} | {3:11.4e} | {4:11.4e} | {5:9.3e} | {6:7.1f}".format(
                index,
                result["instance"]["name"][:11],
                feasible_str,
                _to_float_or_nan(result["computed"]["objective"]),
                np.nan,
                _to_float_or_nan(result["computed"]["total_violation"]),
                _to_float_or_nan(result["computed"]["elapsed_time"]),
            )
        )
        index += 1

    print("-----+-------------+----------+-------------+-------------+-----------+--------")

    return results


#######################################################################################################################
def write_csv(results: list) -> None:
    headers = [
        "name",
        "number_of_variables",
        "number_of_constraints",
        "termination_status",
        "is_found_feasible_solution",
        "objective",
        "total_violation",
        "elapsed_time",
        "number_of_pdlp_iterations",
        "number_of_cdcl_iterations",
        "number_of_lagrange_dual_iterations",
        "number_of_local_search_iterations",
        "number_of_tabu_search_iterations",
        "number_of_tabu_search_loops",
    ]
    with open("batch_result.csv", "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(headers)

        for result in results:
            writer.writerow(
                [
                    result["instance"]["name"],
                    result["instance"]["number_of_variables"],
                    result["instance"]["number_of_constraints"],
                    result["computed"]["termination_status"],
                    result["computed"]["is_found_feasible_solution"],
                    result["computed"]["objective"],
                    result["computed"]["total_violation"],
                    result["computed"]["elapsed_time"],
                    result["computed"]["number_of_pdlp_iterations"],
                    result["computed"]["number_of_cdcl_iterations"],
                    result["computed"]["number_of_lagrange_dual_iterations"],
                    result["computed"]["number_of_local_search_iterations"],
                    result["computed"]["number_of_tabu_search_iterations"],
                    result["computed"]["number_of_tabu_search_loops"],
                ]
            )


#######################################################################################################################
def main() -> None:
    parser = argparse.ArgumentParser(description="A script for batch execution of printemps")
    parser.add_argument(
        "executable",
        help="specify the executable of printemps.",
        type=str,
    )

    parser.add_argument(
        "mps_list",
        help="specify the mps list file name.",
        type=str,
    )

    parser.add_argument(
        "-p",
        "--option",
        help="specify the option file name.",
        type=str,
    )

    args = parser.parse_args()

    mps_list_file_name = args.mps_list

    with open(mps_list_file_name, "r") as f:
        mps_list = json.load(f)

    results = run_batch(args.executable, mps_list, args.option)

    with open("batch_result.json", "w") as f:
        json.dump(results, f, indent=4)

    write_csv(results)


#######################################################################################################################
if __name__ == "__main__":
    main()

#######################################################################################################################
# END
#######################################################################################################################
