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
TEST(TestVectorUtility, count_duplicate) {
    std::vector<int>         v_int_0  = {1, 2, 3, 4, 5};
    std::vector<int>         v_int_1  = {1, 1, 3, 4, 5};
    std::vector<double>      v_double = {1.0, 1.0, 3.0, 4.0, 1.0};
    std::vector<std::string> v_string = {"a", "a", "a", "b", "a"};

    EXPECT_EQ(0, utility::count_duplicate(v_int_0));
    EXPECT_EQ(1, utility::count_duplicate(v_int_1));
    EXPECT_EQ(2, utility::count_duplicate(v_double));
    EXPECT_EQ(3, utility::count_duplicate(v_string));
}

/*****************************************************************************/
TEST(TestVectorUtility, count) {
    std::vector<int>         v_int_0  = {1, 2, 3, 4, 5};
    std::vector<int>         v_int_1  = {1, 1, 3, 4, 5};
    std::vector<double>      v_double = {1.0, 1.0, 3.0, 4.0, 1.0};
    std::vector<std::string> v_string = {"a", "a", "a", "b", "a"};

    EXPECT_EQ(1, utility::count(v_int_0, 1));
    EXPECT_EQ(2, utility::count(v_int_1, 1));
    EXPECT_EQ(3, utility::count(v_double, 1.0));
    std::string key = "a";
    EXPECT_EQ(4, utility::count(v_string, key));
}

/*****************************************************************************/
TEST(TestVectorUtility, min) {
    std::vector<int>    v_int    = {-3, -2, -1, -20, 10, 2, 3, 4, 5};
    std::vector<double> v_double = {-5.0,  -4.0, -3.0, -2.0, -1.0,
                                    -30.0, 20.0, 2.0,  3.0};
    EXPECT_EQ(-20, utility::min(v_int));
    EXPECT_DOUBLE_EQ(-30.0, utility::min(v_double));
}

/*****************************************************************************/
TEST(TestVectorUtility, max) {
    std::vector<int>    v_int    = {-3, -2, -1, -20, 10, 2, 3, 4, 5};
    std::vector<double> v_double = {-5.0,  -4.0, -3.0, -2.0, -1.0,
                                    -30.0, 20.0, 2.0,  3.0};
    EXPECT_EQ(10, utility::max(v_int));
    EXPECT_DOUBLE_EQ(20.0, utility::max(v_double));
}

/*****************************************************************************/
TEST(TestVectorUtility, max_abs) {
    std::vector<int>    v_int    = {-3, -2, -1, -10, 20, 2, 3, 4, 5};
    std::vector<double> v_double = {-5.0,  -4.0, -3.0, -2.0, -1.0,
                                    -20.0, 30.0, 2.0,  3.0};
    EXPECT_EQ(20, utility::max_abs(v_int));
    EXPECT_DOUBLE_EQ(30.0, utility::max_abs(v_double));

    // Negative element has the largest absolute value
    std::vector<int>    v_int_negative    = {-25, -2, 10, 20};
    std::vector<double> v_double_negative = {-35.5, -4.0, 10.0, 30.0};
    EXPECT_EQ(25, utility::max_abs(v_int_negative));
    EXPECT_DOUBLE_EQ(35.5, utility::max_abs(v_double_negative));
}

/*****************************************************************************/
TEST(TestVectorUtility, argmin) {
    std::vector<int>    v_int    = {-3, -2, -1, -20, 10, 2, 3, 4, 5};
    std::vector<double> v_double = {-5.0,  -4.0, -3.0, -2.0, -1.0,
                                    -30.0, 20.0, 2.0,  3.0};
    EXPECT_EQ(3, utility::argmin(v_int));
    EXPECT_EQ(5, utility::argmin(v_double));
}

/*****************************************************************************/
TEST(TestVectorUtility, argmax) {
    std::vector<int>    v_int    = {-3, -2, -1, -20, 10, 2, 3, 4, 5};
    std::vector<double> v_double = {-5.0,  -4.0, -3.0, -2.0, -1.0,
                                    -30.0, 20.0, 2.0,  3.0};
    EXPECT_EQ(4, utility::argmax(v_int));
    EXPECT_EQ(6, utility::argmax(v_double));
}

/*****************************************************************************/
TEST(TestVectorUtility, sequence) {
    int min = 5;
    int max = 100;

    std::vector<int> seq_1 = utility::sequence(max);
    ASSERT_EQ(max, static_cast<int>(seq_1.size()));
    for (int i = 0; i < max; i++) {
        EXPECT_EQ(i, seq_1[i]);
    }

    std::vector<int> seq_2 = utility::sequence(min, max);
    ASSERT_EQ(max - min, static_cast<int>(seq_2.size()));
    for (int i = min; i < max; i++) {
        EXPECT_EQ(i, seq_2[i - min]);
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
