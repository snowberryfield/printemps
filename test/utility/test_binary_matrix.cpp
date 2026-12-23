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
TEST(TestBinaryMatrix, setup) {
    utility::BinaryMatrix binary_matrix(10, 20);

    EXPECT_EQ(10, binary_matrix.number_of_rows());
    EXPECT_EQ(20, binary_matrix.number_of_columns());
}

/*****************************************************************************/
TEST(TestBinaryMatrix, inverse_and_rank) {
    {
        utility::BinaryMatrix binary_matrix(3, 3);

        for (int i = 0; i < 3; i++) {
            binary_matrix[i][i] = 1;
        }
        auto result = binary_matrix.inverse_and_rank();
        EXPECT_EQ(1, result.first[0][0]);
        EXPECT_EQ(1, result.first[1][1]);
        EXPECT_EQ(1, result.first[2][2]);
        EXPECT_EQ(3, result.second);
    }

    {
        utility::BinaryMatrix binary_matrix(3, 3);

        for (int i = 0; i < 3; i++) {
            binary_matrix[i][i] = 1;
        }
        binary_matrix[0][1] = 1;

        auto result = binary_matrix.inverse_and_rank();
        EXPECT_EQ(1, result.first[0][0]);
        EXPECT_EQ(1, result.first[0][1]);
        EXPECT_EQ(0, result.first[0][2]);
        EXPECT_EQ(0, result.first[1][0]);
        EXPECT_EQ(1, result.first[1][1]);
        EXPECT_EQ(0, result.first[1][2]);
        EXPECT_EQ(0, result.first[2][0]);
        EXPECT_EQ(0, result.first[2][1]);
        EXPECT_EQ(1, result.first[2][2]);
        EXPECT_EQ(3, result.second);
    }

    // Matrix requiring row swap (pivoting)
    {
        utility::BinaryMatrix binary_matrix(3, 3);
        binary_matrix[0][1] = 1;
        binary_matrix[1][0] = 1;
        binary_matrix[1][2] = 1;
        binary_matrix[2][2] = 1;

        auto result = binary_matrix.inverse_and_rank();
        EXPECT_EQ(3, result.second);
        EXPECT_EQ(0, result.first[0][0]);
        EXPECT_EQ(1, result.first[0][1]);
        EXPECT_EQ(1, result.first[0][2]);
        EXPECT_EQ(1, result.first[1][0]);
        EXPECT_EQ(0, result.first[1][1]);
        EXPECT_EQ(0, result.first[1][2]);
        EXPECT_EQ(0, result.first[2][0]);
        EXPECT_EQ(0, result.first[2][1]);
        EXPECT_EQ(1, result.first[2][2]);
    }

    {
        utility::BinaryMatrix binary_matrix(3, 3);

        for (int i = 0; i < 3; i++) {
            binary_matrix[i][i] = 1;
        }
        binary_matrix[2][2] = 0;

        auto result = binary_matrix.inverse_and_rank();
        EXPECT_EQ(2, result.second);
    }
}

/*****************************************************************************/
TEST(TestBinaryMatrix, reachability) {
    // 4-cycle: every node reaches every node
    {
        auto binary_matrix  = utility::BinaryMatrix::identity(4);
        binary_matrix[0][1] = 1;
        binary_matrix[1][2] = 1;
        binary_matrix[2][3] = 1;
        binary_matrix[3][0] = 1;
        auto reachability   = binary_matrix.reachability();

        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                EXPECT_EQ(1, reachability[i][j]);
            }
        }
    }

    // DAG with disconnected component: 0 -> 1 -> 2, and isolated 3
    {
        auto binary_matrix  = utility::BinaryMatrix::identity(4);
        binary_matrix[0][1] = 1;
        binary_matrix[1][2] = 1;
        auto reachability   = binary_matrix.reachability();

        EXPECT_EQ(1, reachability[0][0]);
        EXPECT_EQ(1, reachability[0][1]);
        EXPECT_EQ(1, reachability[0][2]);
        EXPECT_EQ(0, reachability[0][3]);
        EXPECT_EQ(0, reachability[1][0]);
        EXPECT_EQ(1, reachability[1][1]);
        EXPECT_EQ(1, reachability[1][2]);
        EXPECT_EQ(0, reachability[1][3]);
        EXPECT_EQ(0, reachability[2][0]);
        EXPECT_EQ(0, reachability[2][1]);
        EXPECT_EQ(1, reachability[2][2]);
        EXPECT_EQ(0, reachability[2][3]);
        EXPECT_EQ(0, reachability[3][0]);
        EXPECT_EQ(0, reachability[3][1]);
        EXPECT_EQ(0, reachability[3][2]);
        EXPECT_EQ(1, reachability[3][3]);
    }
}
/*****************************************************************************/
TEST(TestBinaryMatrix, identity) {
    {
        auto identity = utility::BinaryMatrix::identity(2);
        EXPECT_EQ(2, identity.number_of_columns());
        EXPECT_EQ(2, identity.number_of_rows());
        EXPECT_EQ(1, identity[0][0]);
        EXPECT_EQ(0, identity[0][1]);
        EXPECT_EQ(0, identity[1][0]);
        EXPECT_EQ(1, identity[1][1]);
    }

    {
        auto identity = utility::BinaryMatrix::identity(3);
        EXPECT_EQ(3, identity.number_of_columns());
        EXPECT_EQ(3, identity.number_of_rows());
        EXPECT_EQ(1, identity[0][0]);
        EXPECT_EQ(0, identity[0][1]);
        EXPECT_EQ(0, identity[0][2]);
        EXPECT_EQ(0, identity[1][0]);
        EXPECT_EQ(1, identity[1][1]);
        EXPECT_EQ(0, identity[1][2]);
        EXPECT_EQ(0, identity[2][0]);
        EXPECT_EQ(0, identity[2][1]);
        EXPECT_EQ(1, identity[2][2]);
    }
}

/*****************************************************************************/
TEST(TestBinaryMatrix, dot) {
    // Matrix-vector dot product over GF(2)
    {
        utility::BinaryMatrix matrix(2, 3);
        matrix[0][0] = 1;
        matrix[0][2] = 1;
        matrix[1][0] = 1;
        matrix[1][1] = 1;
        matrix[1][2] = 1;

        const std::vector<int> VECTOR = {1, 1, 1};
        const auto             RESULT = matrix.dot(VECTOR);
        ASSERT_EQ(2U, RESULT.size());
        // Row 0: 1*1 ^ 0*1 ^ 1*1 = 0; Row 1: 1*1 ^ 1*1 ^ 1*1 = 1
        EXPECT_EQ(0, RESULT[0]);
        EXPECT_EQ(1, RESULT[1]);
    }

    // Matrix-matrix dot product over GF(2): A * A^-1 == I
    {
        utility::BinaryMatrix matrix(3, 3);
        matrix[0][0] = 1;
        matrix[0][1] = 1;
        matrix[1][1] = 1;
        matrix[2][0] = 1;
        matrix[2][2] = 1;

        const auto INVERSE = matrix.inverse_and_rank().first;
        const auto PRODUCT = matrix.dot(INVERSE);
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                EXPECT_EQ(i == j ? 1 : 0, PRODUCT[i][j]);
            }
        }
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
