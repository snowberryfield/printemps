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
TEST(TestSparseFunction, distance) {
    printemps::utility::sparse::Vector x;
    x.values = std::vector<double>{1.0, 2.0, 3.0};
    printemps::utility::sparse::Vector y;
    y.values = std::vector<double>{3.0, 6.0, 9.0};

    EXPECT_DOUBLE_EQ(4.0 + 16.0 + 36.0,
                     printemps::utility::sparse::squared_distance(x, y));
    EXPECT_DOUBLE_EQ(std::sqrt(4.0 + 16.0 + 36.0),
                     printemps::utility::sparse::distance(x, y));
}

/*****************************************************************************/
TEST(TestSparseFunction, sum) {
    printemps::utility::sparse::Vector x;
    x.values = std::vector<double>{1.0, 2.0, 3.0};
    printemps::utility::sparse::Vector y;
    y.values = std::vector<double>{3.0, 6.0, 9.0};

    printemps::utility::sparse::Vector result(3);
    printemps::utility::sparse::sum(&result, x, y);

    EXPECT_DOUBLE_EQ(4.0, result[0]);
    EXPECT_DOUBLE_EQ(8.0, result[1]);
    EXPECT_DOUBLE_EQ(12.0, result[2]);
}

/*****************************************************************************/
TEST(TestSparseFunction, subtract) {
    printemps::utility::sparse::Vector x;
    x.values = std::vector<double>{1.0, 2.0, 3.0};
    printemps::utility::sparse::Vector y;
    y.values = std::vector<double>{3.0, 6.0, 9.0};

    printemps::utility::sparse::Vector result(3);
    printemps::utility::sparse::subtract(&result, x, y);

    EXPECT_DOUBLE_EQ(-2.0, result[0]);
    EXPECT_DOUBLE_EQ(-4.0, result[1]);
    EXPECT_DOUBLE_EQ(-6.0, result[2]);
}

/*****************************************************************************/
TEST(TestSparseFunction, linear_combination_two_vectors) {
    printemps::utility::sparse::Vector x;
    x.values = std::vector<double>{1.0, 2.0, 3.0};
    printemps::utility::sparse::Vector y;
    y.values = std::vector<double>{3.0, 6.0, 9.0};

    printemps::utility::sparse::Vector result(3);
    printemps::utility::sparse::linear_combination(  //
        &result, 2.0, x, 3.0, y);

    EXPECT_DOUBLE_EQ(11.0, result[0]);
    EXPECT_DOUBLE_EQ(22.0, result[1]);
    EXPECT_DOUBLE_EQ(33.0, result[2]);
}

/*****************************************************************************/
TEST(TestSparseFunction, linear_combination_three_vectors) {
    printemps::utility::sparse::Vector x;
    x.values = std::vector<double>{1.0, 2.0, 3.0};
    printemps::utility::sparse::Vector y;
    y.values = std::vector<double>{3.0, 6.0, 9.0};
    printemps::utility::sparse::Vector z;
    z.values = std::vector<double>{5.0, 10.0, 15.0};

    printemps::utility::sparse::Vector result(3);
    printemps::utility::sparse::linear_combination(  //
        &result, 2.0, x, 3.0, y, 4.0, z);

    EXPECT_DOUBLE_EQ(31.0, result[0]);
    EXPECT_DOUBLE_EQ(62.0, result[1]);
    EXPECT_DOUBLE_EQ(93.0, result[2]);
}

/*****************************************************************************/
TEST(TestSparseFunction, linear_combination_vector_list) {
    printemps::utility::sparse::Vector x;
    x.values = std::vector<double>{1.0, 2.0, 3.0};
    printemps::utility::sparse::Vector y;
    y.values = std::vector<double>{3.0, 6.0, 9.0};
    printemps::utility::sparse::Vector z;
    z.values = std::vector<double>{5.0, 10.0, 15.0};

    printemps::utility::sparse::Vector result(3);

    printemps::utility::sparse::linear_combination(  //
        &result, {2.0, 3.0, 4.0}, {&x, &y, &z});

    EXPECT_DOUBLE_EQ(31.0, result[0]);
    EXPECT_DOUBLE_EQ(62.0, result[1]);
    EXPECT_DOUBLE_EQ(93.0, result[2]);
}

/*****************************************************************************/
TEST(TestSparseFunction, linear_combination_matrix_and_two_vectors) {
    printemps::utility::sparse::Vector x;
    x.values = std::vector<double>{1.0, 2.0, 3.0};
    printemps::utility::sparse::Vector y;
    y.values = std::vector<double>{3.0, 6.0, 9.0};
    printemps::utility::sparse::Vector z;
    z.values = std::vector<double>{5.0, 10.0, 15.0};

    std::vector<double> values         = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
    std::vector<int>    row_indices    = {0, 0, 0, 1, 1, 2};
    std::vector<int>    column_indices = {0, 1, 2, 1, 2, 2};

    utility::sparse::SparseMatrix sparse_matrix(  //
        values, row_indices, column_indices, 3, 3);

    printemps::utility::sparse::Vector result(3);

    printemps::utility::sparse::linear_combination(  //
        &result, 2.0, sparse_matrix, x, 3.0, y, 4.0, z);

    EXPECT_DOUBLE_EQ(41.0, result[0]);
    EXPECT_DOUBLE_EQ(68.0, result[1]);
    EXPECT_DOUBLE_EQ(93.0, result[2]);
}

/*****************************************************************************/
TEST(TestSparseFunction, linear_combination_matrix_and_vector_list) {
    printemps::utility::sparse::Vector x;
    x.values = std::vector<double>{1.0, 2.0, 3.0};
    printemps::utility::sparse::Vector y;
    y.values = std::vector<double>{3.0, 6.0, 9.0};
    printemps::utility::sparse::Vector z;
    z.values = std::vector<double>{5.0, 10.0, 15.0};

    std::vector<double> values         = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
    std::vector<int>    row_indices    = {0, 0, 0, 1, 1, 2};
    std::vector<int>    column_indices = {0, 1, 2, 1, 2, 2};

    utility::sparse::SparseMatrix sparse_matrix(  //
        values, row_indices, column_indices, 3, 3);

    printemps::utility::sparse::Vector result(3);

    printemps::utility::sparse::linear_combination(  //
        &result, 2.0, sparse_matrix, x, {3.0, 4.0}, {&y, &z});

    EXPECT_DOUBLE_EQ(41.0, result[0]);
    EXPECT_DOUBLE_EQ(68.0, result[1]);
    EXPECT_DOUBLE_EQ(93.0, result[2]);
}

/*****************************************************************************/
TEST(TestSparseFunction, dot_dot) {
    printemps::utility::sparse::Vector x;
    x.values = std::vector<double>{1.0, 2.0, 3.0, 4.0};
    printemps::utility::sparse::Vector y;
    y.values = std::vector<double>{3.0, 6.0, 9.0};

    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 3, 4);

    printemps::utility::sparse::Vector result(3);

    EXPECT_DOUBLE_EQ(360.0, printemps::utility::sparse::dot_dot(
                                &result, y, sparse_matrix, x));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
