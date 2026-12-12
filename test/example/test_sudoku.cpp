/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;

/*****************************************************************************/
TEST(TestSudoku, sudoku) {
    const std::vector<std::vector<int>> INITIAL = {
        {0, 0, 5, 3, 0, 0, 0, 0, 0},  //
        {8, 0, 0, 0, 0, 0, 0, 2, 0},  //
        {0, 7, 0, 0, 1, 0, 5, 0, 0},  //
        {4, 0, 0, 0, 0, 5, 3, 0, 0},  //
        {0, 1, 0, 0, 7, 0, 0, 0, 6},  //
        {0, 0, 3, 2, 0, 0, 0, 8, 0},  //
        {0, 6, 0, 5, 0, 0, 0, 0, 9},  //
        {0, 0, 4, 0, 0, 0, 0, 3, 0},  //
        {0, 0, 0, 0, 0, 9, 7, 0, 0}};
    constexpr int BOARD_SIZE = 9;
    constexpr int BLOCK_SIZE = 3;

    model::IPModel model;
    auto&          x =
        model.create_variables("x", {BOARD_SIZE, BOARD_SIZE, BOARD_SIZE}, 0, 1);

    auto& expression_block = model.create_expressions(
        "expression_block", {BLOCK_SIZE, BLOCK_SIZE, BOARD_SIZE});
    for (int i = 0; i < BLOCK_SIZE; i++) {
        for (int j = 0; j < BLOCK_SIZE; j++) {
            for (int k = 0; k < BOARD_SIZE; k++) {
                for (int row = i * BLOCK_SIZE; row < (i + 1) * BLOCK_SIZE;
                     row++) {
                    for (int column = j * BLOCK_SIZE;
                         column < (j + 1) * BLOCK_SIZE; column++) {
                        expression_block(i, j, k) += x(row, column, k);
                    }
                }
            }
        }
    }
    expression_block.disable();

    auto& constraint_number =
        model.create_constraints("constraint_number", {BOARD_SIZE, BOARD_SIZE});
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int column = 0; column < BOARD_SIZE; column++) {
            constraint_number(row, column) =
                x.selection({row, column, model_component::Range::All});
        }
    }

    auto& constraint_row =
        model.create_constraints("constraint_row", {BOARD_SIZE, BOARD_SIZE});
    for (int column = 0; column < BOARD_SIZE; column++) {
        for (int number = 0; number < BOARD_SIZE; number++) {
            constraint_row(column, number) =
                x.selection({model_component::Range::All, column, number});
        }
    }

    auto& constraint_column =
        model.create_constraints("constraint_column", {BOARD_SIZE, BOARD_SIZE});
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int number = 0; number < BOARD_SIZE; number++) {
            constraint_column(row, number) =
                x.selection({row, model_component::Range::All, number});
        }
    }

    auto& constraint_block = model.create_constraints(
        "constraint_block", {BLOCK_SIZE, BLOCK_SIZE, BOARD_SIZE});
    for (int i = 0; i < BLOCK_SIZE; i++) {
        for (int j = 0; j < BLOCK_SIZE; j++) {
            for (int number = 0; number < BOARD_SIZE; number++) {
                constraint_block(i, j, number) =
                    expression_block(i, j, number) == 1;
            }
        }
    }

    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int column = 0; column < BOARD_SIZE; column++) {
            if (INITIAL[row][column] > 0) {
                x(row, column, INITIAL[row][column] - 1).fix_by(1);
            }
        }
    }

    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.tabu_search.initial_tabu_tenure = 5;
    option.tabu_search.outer_iteration_max = 1000;

    const auto RESULT = solver::solve(&model, option);
    EXPECT_TRUE(RESULT.solution.is_feasible());

    std::vector<std::vector<int>> answer(BOARD_SIZE,
                                         std::vector<int>(BOARD_SIZE, 0));
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int column = 0; column < BOARD_SIZE; column++) {
            for (int number = 0; number < BOARD_SIZE; number++) {
                answer[row][column] +=
                    (number + 1) *
                    RESULT.solution.variables("x").values(row, column, number);
            }
            EXPECT_GE(answer[row][column], 1);
            EXPECT_LE(answer[row][column], BOARD_SIZE);
            if (INITIAL[row][column] > 0) {
                EXPECT_EQ(INITIAL[row][column], answer[row][column]);
            }
        }
    }

    for (int i = 0; i < BOARD_SIZE; i++) {
        std::vector<int> row_seen(BOARD_SIZE + 1, 0);
        std::vector<int> column_seen(BOARD_SIZE + 1, 0);
        for (int j = 0; j < BOARD_SIZE; j++) {
            row_seen[answer[i][j]]++;
            column_seen[answer[j][i]]++;
        }
        for (int number = 1; number <= BOARD_SIZE; number++) {
            EXPECT_EQ(1, row_seen[number]);
            EXPECT_EQ(1, column_seen[number]);
        }
    }

    for (int block_row = 0; block_row < BLOCK_SIZE; block_row++) {
        for (int block_column = 0; block_column < BLOCK_SIZE; block_column++) {
            std::vector<int> block_seen(BOARD_SIZE + 1, 0);
            for (int row = block_row * BLOCK_SIZE;
                 row < (block_row + 1) * BLOCK_SIZE; row++) {
                for (int column = block_column * BLOCK_SIZE;
                     column < (block_column + 1) * BLOCK_SIZE; column++) {
                    block_seen[answer[row][column]]++;
                }
            }
            for (int number = 1; number <= BOARD_SIZE; number++) {
                EXPECT_EQ(1, block_seen[number]);
            }
        }
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
