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
class TestSparseMatrix : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestSparseMatrix, constructor_without_arg) {
    utility::sparse::SparseMatrix sparse_matrix;

    EXPECT_TRUE(sparse_matrix.values.empty());
    EXPECT_TRUE(sparse_matrix.row_indices.empty());
    EXPECT_TRUE(sparse_matrix.column_indices.empty());
    EXPECT_EQ(0, sparse_matrix.number_of_rows);
    EXPECT_EQ(0, sparse_matrix.number_of_columns);
    EXPECT_DOUBLE_EQ(0.0, sparse_matrix.norm_one);
    EXPECT_DOUBLE_EQ(0.0, sparse_matrix.norm_infty);
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, constructor_with_arg) {
    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 3, 4);

    EXPECT_EQ(6, static_cast<int>(sparse_matrix.values.size()));
    EXPECT_EQ(6, static_cast<int>(sparse_matrix.row_indices.size()));
    EXPECT_EQ(6, static_cast<int>(sparse_matrix.column_indices.size()));
    EXPECT_EQ(3, sparse_matrix.number_of_rows);
    EXPECT_EQ(4, sparse_matrix.number_of_columns);
    EXPECT_DOUBLE_EQ(8.0, sparse_matrix.norm_one);
    EXPECT_DOUBLE_EQ(6.0, sparse_matrix.norm_infty);
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, initialize) {
    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 3, 4);

    sparse_matrix.initialize();

    EXPECT_TRUE(sparse_matrix.values.empty());
    EXPECT_TRUE(sparse_matrix.row_indices.empty());
    EXPECT_TRUE(sparse_matrix.column_indices.empty());
    EXPECT_EQ(0, sparse_matrix.number_of_rows);
    EXPECT_EQ(0, sparse_matrix.number_of_columns);
    EXPECT_DOUBLE_EQ(0.0, sparse_matrix.norm_one);
    EXPECT_DOUBLE_EQ(0.0, sparse_matrix.norm_infty);
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, setup) {
    utility::sparse::SparseMatrix sparse_matrix;

    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};

    sparse_matrix.setup(values, row_indices, column_indices, 3, 4);

    EXPECT_EQ(6, static_cast<int>(sparse_matrix.values.size()));
    EXPECT_EQ(6, static_cast<int>(sparse_matrix.row_indices.size()));
    EXPECT_EQ(6, static_cast<int>(sparse_matrix.column_indices.size()));
    EXPECT_EQ(3, sparse_matrix.number_of_rows);
    EXPECT_EQ(4, sparse_matrix.number_of_columns);
    EXPECT_DOUBLE_EQ(8.0, sparse_matrix.norm_one);
    EXPECT_DOUBLE_EQ(6.0, sparse_matrix.norm_infty);
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, setup_csr) {
    utility::sparse::SparseMatrix sparse_matrix;

    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};
    std::vector<int>    row_ptrs       = {0, 2, 4, 6};

    sparse_matrix.setup_csr(std::move(values), std::move(row_indices),
                            std::move(column_indices), std::move(row_ptrs), 3,
                            4);

    EXPECT_EQ(6, static_cast<int>(sparse_matrix.values.size()));
    EXPECT_EQ(3, sparse_matrix.number_of_rows);
    EXPECT_EQ(4, sparse_matrix.number_of_columns);
    EXPECT_DOUBLE_EQ(8.0, sparse_matrix.norm_one);
    EXPECT_DOUBLE_EQ(6.0, sparse_matrix.norm_infty);
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, pock_chambolle_scaling) {
    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 3, 4);

    sparse_matrix.pock_chambolle_scaling();
    // Checked by printing as dense form.
    // sparse_matrix.print_as_dense();

    for (int i = 0; i < static_cast<int>(sparse_matrix.values.size()); i++) {
        auto invert_scaled =
            sparse_matrix.values[i] *
            sparse_matrix.row_scaler[sparse_matrix.row_indices[i]] *
            sparse_matrix.column_scaler[sparse_matrix.column_indices[i]];
        EXPECT_NEAR(values[i], invert_scaled, 1e-12);
    }
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, ruiz_scaling) {
    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 3, 4);

    sparse_matrix.ruiz_scaling(10);
    // Checked by printing as dense form.
    // sparse_matrix.print_as_dense();

    for (int i = 0; i < static_cast<int>(sparse_matrix.values.size()); i++) {
        auto invert_scaled =
            sparse_matrix.values[i] *
            sparse_matrix.row_scaler[sparse_matrix.row_indices[i]] *
            sparse_matrix.column_scaler[sparse_matrix.column_indices[i]];
        EXPECT_NEAR(values[i], invert_scaled, 1e-12);
    }
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, transpose) {
    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 3, 4);

    auto transposed = sparse_matrix.transpose();
    EXPECT_EQ(4, transposed.number_of_rows);
    EXPECT_EQ(3, transposed.number_of_columns);
    EXPECT_EQ(6, static_cast<int>(transposed.values.size()));
    EXPECT_DOUBLE_EQ(11.0, transposed.norm_one);
    EXPECT_DOUBLE_EQ(6.0, transposed.norm_infty);

    /// (A^T)^T == A via dot product verification
    auto                    double_transposed = transposed.transpose();
    utility::sparse::Vector x;
    x.values      = std::vector<double>{1.0, 2.0, 3.0, 4.0};
    auto y_orig   = sparse_matrix.dot(x);
    auto y_double = double_transposed.dot(x);
    ASSERT_EQ(y_orig.values.size(), y_double.values.size());
    for (size_t i = 0; i < y_orig.values.size(); i++) {
        EXPECT_DOUBLE_EQ(y_orig[i], y_double[i]);
    }
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, dot_with_buffer) {
    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 3, 4);

    printemps::utility::sparse::Vector x;
    printemps::utility::sparse::Vector y(3);
    x.values = std::vector<double>{1, 2, 3, 4};

    sparse_matrix.dot(&y, x);
    EXPECT_EQ(7, y[0]);
    EXPECT_EQ(22, y[1]);
    EXPECT_EQ(23, y[2]);
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, dot_without_buffer) {
    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1, 2, 2};
    std::vector<int>    column_indices = {0, 2, 1, 3, 0, 2};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 3, 4);

    printemps::utility::sparse::Vector x;
    printemps::utility::sparse::Vector y;
    x.values = std::vector<double>{1, 2, 3, 4};

    y = sparse_matrix.dot(x);
    EXPECT_EQ(7, y[0]);
    EXPECT_EQ(22, y[1]);
    EXPECT_EQ(23, y[2]);

    /// Dimension mismatch throws std::runtime_error
    utility::sparse::Vector wrong_x(2);
    EXPECT_THROW(sparse_matrix.dot(wrong_x), std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, dot_unrolled) {
    // 3x6 matrix with row lengths 6 (4 + 2), 0, and 5 (4 + 1)
    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0,
                                          2.0, 1.0, 3.0, 5.0, -1.0};
    std::vector<int>    row_indices    = {0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2};
    std::vector<int>    column_indices = {0, 1, 2, 3, 4, 5, 0, 1, 3, 4, 5};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 3, 6);

    utility::sparse::Vector x(6);
    x.values = {1.0, -2.0, 3.0, -4.0, 5.0, -6.0};
    utility::sparse::Vector result(3, 99.0);
    sparse_matrix.dot(&result, x);

    // Row 0: 1*1 + 2*(-2) + 3*3 + 4*(-4) + 5*5 + 6*(-6) = -21
    // Row 1: 0
    // Row 2: 2*1 + 1*(-2) + 3*(-4) + 5*5 + (-1)*(-6) = 19
    EXPECT_DOUBLE_EQ(-21.0, result[0]);
    EXPECT_DOUBLE_EQ(0.0, result[1]);
    EXPECT_DOUBLE_EQ(19.0, result[2]);
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, scale_row_and_column) {
    std::vector<double> values         = {1.0, 2.0, 3.0, 4.0};
    std::vector<int>    row_indices    = {0, 0, 1, 1};
    std::vector<int>    column_indices = {0, 1, 0, 1};

    utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                column_indices, 2, 2);

    utility::sparse::Diagonal row_weights(2);
    row_weights[0]  = 2.0;
    row_weights[1]  = 3.0;
    auto scaled_row = sparse_matrix.scale_row(row_weights);

    utility::sparse::Diagonal column_weights(2);
    column_weights[0] = 0.5;
    column_weights[1] = 4.0;
    auto scaled       = scaled_row.scale_column(column_weights);

    /// Expected: [[1*2*0.5, 2*2*4], [3*3*0.5, 4*3*4]] = [[1, 16], [4.5, 48]]
    utility::sparse::Vector ones;
    ones.values = {1.0, 1.0};
    auto y      = scaled.dot(ones);
    EXPECT_DOUBLE_EQ(17.0, y[0]);
    EXPECT_DOUBLE_EQ(52.5, y[1]);

    /// Dimension mismatch throws std::runtime_error
    utility::sparse::Diagonal wrong_weights(3);
    EXPECT_THROW(sparse_matrix.scale_row(wrong_weights), std::runtime_error);
    EXPECT_THROW(sparse_matrix.scale_column(wrong_weights), std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestSparseMatrix, scaling_sub_unit_values) {
    std::vector<double> values         = {0.25, 0.04};
    std::vector<int>    row_indices    = {0, 1};
    std::vector<int>    column_indices = {0, 1};

    {
        utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                    column_indices, 2, 2);
        sparse_matrix.ruiz_scaling(5);
        EXPECT_NEAR(1.0, sparse_matrix.values[0], 1e-6);
        EXPECT_NEAR(1.0, sparse_matrix.values[1], 1e-6);
    }

    {
        utility::sparse::SparseMatrix sparse_matrix(values, row_indices,
                                                    column_indices, 2, 2);
        sparse_matrix.pock_chambolle_scaling();
        EXPECT_NEAR(1.0, sparse_matrix.values[0], 1e-6);
        EXPECT_NEAR(1.0, sparse_matrix.values[1], 1e-6);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/