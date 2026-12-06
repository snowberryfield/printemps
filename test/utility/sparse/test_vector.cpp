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
TEST(TestSparseVector, constructor_without_arg) {
    utility::sparse::Vector vector;

    EXPECT_TRUE(vector.values.empty());
}

/*****************************************************************************/
TEST(TestSparseVector, constructor_with_arg) {
    utility::sparse::Vector vector(5, 1.0);

    EXPECT_EQ(5, static_cast<int>(vector.size()));
    EXPECT_DOUBLE_EQ(1, vector[0]);
    EXPECT_DOUBLE_EQ(1, vector[4]);
}

/*****************************************************************************/
TEST(TestSparseVector, initialize) {
    utility::sparse::Vector vector(5, 1.0);
    vector.initialize();
    EXPECT_TRUE(vector.values.empty());
}

/*****************************************************************************/
TEST(TestSparseVector, setup) {
    utility::sparse::Vector vector;
    vector.setup(5, 1.0);

    EXPECT_EQ(5, static_cast<int>(vector.size()));
    EXPECT_DOUBLE_EQ(1, vector[0]);
    EXPECT_DOUBLE_EQ(1, vector[4]);
}

/*****************************************************************************/
TEST(TestSparseVector, max) {
    utility::sparse::Vector vector(5, 0.0);
    vector[0] = 2.0;
    vector[1] = 5.0;
    vector[2] = 4.0;
    vector[3] = 1.0;
    vector[4] = 3.0;
    EXPECT_DOUBLE_EQ(5.0, vector.max());
}

/*****************************************************************************/
TEST(TestSparseVector, min) {
    utility::sparse::Vector vector(5, 0.0);
    vector[0] = 2.0;
    vector[1] = 5.0;
    vector[2] = 4.0;
    vector[3] = 1.0;
    vector[4] = 3.0;
    EXPECT_DOUBLE_EQ(1.0, vector.min());
}

/*****************************************************************************/
TEST(TestSparseVector, square_sum) {
    utility::sparse::Vector vector(5, 0.0);
    vector[0] = -2.0;
    vector[1] = 5.0;
    vector[2] = -4.0;
    vector[3] = 1.0;
    vector[4] = -3.0;
    EXPECT_DOUBLE_EQ(55.0, vector.square_sum());
}

/*****************************************************************************/
TEST(TestSparseVector, norm_without_arg) {
    utility::sparse::Vector vector(5, 0.0);
    vector[0] = -2.0;
    vector[1] = 5.0;
    vector[2] = -4.0;
    vector[3] = 1.0;
    vector[4] = -3.0;
    EXPECT_DOUBLE_EQ(sqrt(55.0), vector.norm());
}

/*****************************************************************************/
TEST(TestSparseVector, norm_with_arg) {
    utility::sparse::Vector vector(5, 0.0);
    vector[0] = -2.0;
    vector[1] = 5.0;
    vector[2] = -4.0;
    vector[3] = 1.0;
    vector[4] = -3.0;
    EXPECT_DOUBLE_EQ(sqrt(55.0), vector.norm(2.0));
    EXPECT_DOUBLE_EQ(15.0, vector.norm(1.0));
}

/*****************************************************************************/
TEST(TestSparseVector, size) {
    /// This test is covered by constructor_with_arg().
}

/*****************************************************************************/
TEST(TestSparseVector, reset) {
    utility::sparse::Vector vector(5, 0.0);
    vector[0] = -2.0;
    vector[1] = 5.0;
    vector[2] = -4.0;
    vector[3] = 1.0;
    vector[4] = -3.0;
    vector.reset();
    EXPECT_DOUBLE_EQ(0.0, vector[0]);
    EXPECT_DOUBLE_EQ(0.0, vector[1]);
    EXPECT_DOUBLE_EQ(0.0, vector[2]);
    EXPECT_DOUBLE_EQ(0.0, vector[3]);
    EXPECT_DOUBLE_EQ(0.0, vector[4]);
}

/*****************************************************************************/
TEST(TestSparseVector, clamp) {
    utility::sparse::Vector lower_bound(5, -1.0);
    utility::sparse::Vector upper_bound(5, 1.0);

    utility::sparse::Vector vector(5, 0.0);
    vector[0] = -1.5;
    vector[1] = -0.5;
    vector[2] = 0.0;
    vector[3] = 0.5;
    vector[4] = 1.5;
    vector.clamp(lower_bound, upper_bound);

    EXPECT_DOUBLE_EQ(-1.0, vector[0]);
    EXPECT_DOUBLE_EQ(-0.5, vector[1]);
    EXPECT_DOUBLE_EQ(0.0, vector[2]);
    EXPECT_DOUBLE_EQ(0.5, vector[3]);
    EXPECT_DOUBLE_EQ(1.0, vector[4]);
}

/*****************************************************************************/
TEST(TestSparseVector, clamp_positive) {
    utility::sparse::Vector vector(5, 0.0);
    vector[0] = -1.5;
    vector[1] = -0.5;
    vector[2] = 0.0;
    vector[3] = 0.5;
    vector[4] = 1.5;
    vector.clamp_positive();

    EXPECT_DOUBLE_EQ(0.0, vector[0]);
    EXPECT_DOUBLE_EQ(0.0, vector[1]);
    EXPECT_DOUBLE_EQ(0.0, vector[2]);
    EXPECT_DOUBLE_EQ(0.5, vector[3]);
    EXPECT_DOUBLE_EQ(1.5, vector[4]);
}

/*****************************************************************************/
TEST(TestSparseVector, clamp_negative) {
    utility::sparse::Vector vector(5, 0.0);
    vector[0] = -1.5;
    vector[1] = -0.5;
    vector[2] = 0.0;
    vector[3] = 0.5;
    vector[4] = 1.5;
    vector.clamp_negative();

    EXPECT_DOUBLE_EQ(-1.5, vector[0]);
    EXPECT_DOUBLE_EQ(-0.5, vector[1]);
    EXPECT_DOUBLE_EQ(0.0, vector[2]);
    EXPECT_DOUBLE_EQ(0.0, vector[3]);
    EXPECT_DOUBLE_EQ(0.0, vector[4]);
}

/*****************************************************************************/
TEST(TestSparseVector, dot) {
    utility::sparse::Vector vector_0(5, 1.0);
    utility::sparse::Vector vector_1(5, 2.0);

    EXPECT_DOUBLE_EQ(10.0, vector_0.dot(vector_1));
}

/*****************************************************************************/
TEST(TestSparseVector, extend) {
    utility::sparse::Vector vector_0(2, -1.0);
    utility::sparse::Vector vector_1(3, 1.0);

    auto result = vector_0.extend(vector_1);

    EXPECT_EQ(5, static_cast<int>(result.size()));
    EXPECT_DOUBLE_EQ(-1.0, result[0]);
    EXPECT_DOUBLE_EQ(-1.0, result[1]);
    EXPECT_DOUBLE_EQ(1.0, result[2]);
    EXPECT_DOUBLE_EQ(1.0, result[3]);
    EXPECT_DOUBLE_EQ(1.0, result[4]);
}

/*****************************************************************************/
TEST(TestSparseVector, learn) {
    utility::sparse::Vector vector_0(5, 1.0);
    utility::sparse::Vector vector_1(5, 2.0);

    vector_0.learn(vector_1, 0.5);

    EXPECT_DOUBLE_EQ(1.5, vector_0[0]);
    EXPECT_DOUBLE_EQ(1.5, vector_0[4]);
}

/*****************************************************************************/
TEST(TestSparseVector, operator_square_bracket) {
    /// This test is covered by constructor_with_arg().
}

/*****************************************************************************/
TEST(TestSparseVector, operator_plus) {
    utility::sparse::Vector vector(5, 1.0);

    auto vector_plus = +vector;

    EXPECT_DOUBLE_EQ(1.0, vector_plus[0]);
    EXPECT_DOUBLE_EQ(1.0, vector_plus[2]);
}

/*****************************************************************************/
TEST(TestSparseVector, operator_minus) {
    utility::sparse::Vector vector(5, 1.0);

    auto vector_minus = -vector;

    EXPECT_DOUBLE_EQ(-1.0, vector_minus[0]);
    EXPECT_DOUBLE_EQ(-1.0, vector_minus[2]);
}

/*****************************************************************************/
TEST(TestSparseVector, operator_plus_equal_scaler) {
    utility::sparse::Vector vector(5, 1.0);
    vector += 2.0;

    EXPECT_DOUBLE_EQ(3.0, vector[0]);
    EXPECT_DOUBLE_EQ(3.0, vector[2]);
}

/*****************************************************************************/
TEST(TestSparseVector, operator_plus_equal_vector) {
    utility::sparse::Vector vector(5, 1.0);
    vector += utility::sparse::Vector(5, 2.0);

    EXPECT_DOUBLE_EQ(3.0, vector[0]);
    EXPECT_DOUBLE_EQ(3.0, vector[2]);
}

/*****************************************************************************/
TEST(TestSparseVector, operator_minus_equal_scaler) {
    utility::sparse::Vector vector(5, 1.0);
    vector -= 2.0;

    EXPECT_DOUBLE_EQ(-1.0, vector[0]);
    EXPECT_DOUBLE_EQ(-1.0, vector[2]);
}

/*****************************************************************************/
TEST(TestSparseVector, operator_minus_equal_vector) {
    utility::sparse::Vector vector(5, 1.0);
    vector -= utility::sparse::Vector(5, 2.0);

    EXPECT_DOUBLE_EQ(-1.0, vector[0]);
    EXPECT_DOUBLE_EQ(-1.0, vector[2]);
}

/*****************************************************************************/
TEST(TestSparseVector, operator_product_equal) {
    utility::sparse::Vector vector(5, 1.0);
    vector *= 1.5;

    EXPECT_DOUBLE_EQ(1.5, vector[0]);
    EXPECT_DOUBLE_EQ(1.5, vector[2]);
}

/*****************************************************************************/
TEST(TestSparseVector, operator_divide_equal) {
    utility::sparse::Vector vector(5, 1.0);
    vector /= 2.0;

    EXPECT_DOUBLE_EQ(0.5, vector[0]);
    EXPECT_DOUBLE_EQ(0.5, vector[2]);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/