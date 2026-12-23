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
TEST(TestUnorderedMapUtility, to_vector_pair) {
    std::unordered_map<int, double>         umap_int;
    std::unordered_map<std::string, double> umap_str;

    umap_int[0]   = 1.1;
    umap_int[1]   = 2.2;
    umap_str["a"] = 3.3;
    umap_str["b"] = 4.4;
    umap_str["c"] = 5.5;

    auto vector_pair_int = utility::to_vector_pair(umap_int);
    auto vector_pair_str = utility::to_vector_pair(umap_str);

    ASSERT_EQ(2U, vector_pair_int.first.size());
    ASSERT_EQ(2U, vector_pair_int.second.size());
    for (std::size_t i = 0; i < vector_pair_int.first.size(); i++) {
        EXPECT_DOUBLE_EQ(umap_int.at(vector_pair_int.first[i]),
                         vector_pair_int.second[i]);
    }

    ASSERT_EQ(3U, vector_pair_str.first.size());
    ASSERT_EQ(3U, vector_pair_str.second.size());
    for (std::size_t i = 0; i < vector_pair_str.first.size(); i++) {
        EXPECT_DOUBLE_EQ(umap_str.at(vector_pair_str.first[i]),
                         vector_pair_str.second[i]);
    }
}

/*****************************************************************************/
TEST(TestUnorderedMapUtility, to_pair_vector) {
    std::unordered_map<int, double>         umap_int;
    std::unordered_map<std::string, double> umap_str;

    umap_int[0]   = 1.1;
    umap_int[1]   = 2.2;
    umap_str["a"] = 3.3;
    umap_str["b"] = 4.4;
    umap_str["c"] = 5.5;

    auto pair_vector_int = utility::to_pair_vector(umap_int);
    auto pair_vector_str = utility::to_pair_vector(umap_str);
    ASSERT_EQ(2U, pair_vector_int.size());
    for (const auto& entry : pair_vector_int) {
        EXPECT_DOUBLE_EQ(umap_int.at(entry.first), entry.second);
    }

    ASSERT_EQ(3U, pair_vector_str.size());
    for (const auto& entry : pair_vector_str) {
        EXPECT_DOUBLE_EQ(umap_str.at(entry.first), entry.second);
    }
}

/*****************************************************************************/
TEST(TestUnorderedMapUtility, distance_l1) {
    {
        std::unordered_map<std::string, int> first;
        std::unordered_map<std::string, int> second;

        first["a"]  = 10;
        first["b"]  = -20;
        second["b"] = 30;
        second["c"] = -40;
        second["d"] = 50;

        EXPECT_EQ(10 + 50 + 40 + 50, utility::distance_l1(first, second));
        EXPECT_EQ(10 + 50 + 40 + 50, utility::distance_l1(second, first));
    }

    {
        std::unordered_map<std::string, int> first;
        std::unordered_map<std::string, int> second;

        first["a"]  = 10;
        first["b"]  = -20;
        second["b"] = -20;
        second["c"] = -40;
        second["d"] = 50;

        EXPECT_EQ(10 + 0 + 40 + 50, utility::distance_l1(first, second));
        EXPECT_EQ(10 + 0 + 40 + 50, utility::distance_l1(second, first));
    }
}

/*****************************************************************************/
TEST(TestUnorderedMapUtility, distance_l0) {
    {
        std::unordered_map<std::string, int> first;
        std::unordered_map<std::string, int> second;

        first["a"]  = 10;
        first["b"]  = -20;
        second["b"] = 30;
        second["c"] = -40;
        second["d"] = 50;

        EXPECT_EQ(4, utility::distance_l0(first, second));
        EXPECT_EQ(4, utility::distance_l0(second, first));
    }

    {
        std::unordered_map<std::string, int> first;
        std::unordered_map<std::string, int> second;

        first["a"]  = 10;
        first["b"]  = -20;
        second["b"] = -20;
        second["c"] = -40;
        second["d"] = 50;

        EXPECT_EQ(3, utility::distance_l0(first, second));
        EXPECT_EQ(3, utility::distance_l0(second, first));
    }

    {
        std::unordered_map<std::string, int> first;
        std::unordered_map<std::string, int> second;

        first["a"]  = 10;
        first["b"]  = 20;
        first["c"]  = 30;
        second["a"] = 10;
        second["b"] = 20;
        second["c"] = 30;

        EXPECT_EQ(0, utility::distance_l0(first, second));
        EXPECT_EQ(0, utility::distance_l0(second, first));
    }

    {
        std::unordered_map<std::string, int> first;
        std::unordered_map<std::string, int> second;

        first["a"]  = 10;
        first["b"]  = 20;
        first["c"]  = 30;
        second["a"] = 20;
        second["b"] = 30;
        second["c"] = 40;

        EXPECT_EQ(3, utility::distance_l0(first, second));
        EXPECT_EQ(3, utility::distance_l0(second, first));
    }

    {
        std::unordered_map<std::string, int> first;
        std::unordered_map<std::string, int> second;

        first["a"]  = 10;
        first["b"]  = 20;
        first["c"]  = 30;
        second["d"] = 10;
        second["e"] = 20;
        second["f"] = 30;

        EXPECT_EQ(6, utility::distance_l0(first, second));
        EXPECT_EQ(6, utility::distance_l0(second, first));
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
