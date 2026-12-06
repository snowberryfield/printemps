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
class TestUnorderedSetUtility : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestUnorderedSetUtility, intersection_set) {
    std::unordered_set<int>         set_int_0    = {1, 2, 3, 4, 5};
    std::unordered_set<int>         set_int_1    = {3, 4, 5, 6, 7};
    std::unordered_set<std::string> set_string_0 = {"a", "b", "c", "d", "e"};
    std::unordered_set<std::string> set_string_1 = {"c", "d", "e", "f", "g"};

    auto intersection_int = utility::intersection_set(set_int_0, set_int_1);

    auto intersection_str =
        utility::intersection_set(set_string_0, set_string_1);

    EXPECT_EQ(intersection_int.end(), intersection_int.find(1));
    EXPECT_EQ(intersection_int.end(), intersection_int.find(2));
    EXPECT_NE(intersection_int.end(), intersection_int.find(3));
    EXPECT_NE(intersection_int.end(), intersection_int.find(4));
    EXPECT_NE(intersection_int.end(), intersection_int.find(5));
    EXPECT_EQ(intersection_int.end(), intersection_int.find(6));
    EXPECT_EQ(intersection_int.end(), intersection_int.find(7));

    EXPECT_EQ(intersection_str.end(), intersection_str.find("a"));
    EXPECT_EQ(intersection_str.end(), intersection_str.find("b"));
    EXPECT_NE(intersection_str.end(), intersection_str.find("c"));
    EXPECT_NE(intersection_str.end(), intersection_str.find("d"));
    EXPECT_NE(intersection_str.end(), intersection_str.find("e"));
    EXPECT_EQ(intersection_str.end(), intersection_str.find("f"));
    EXPECT_EQ(intersection_str.end(), intersection_str.find("g"));
}

/*****************************************************************************/
TEST_F(TestUnorderedSetUtility, update_intersection_set) {
    std::unordered_set<int>         set_int_0    = {1, 2, 3, 4, 5};
    std::unordered_set<int>         set_int_1    = {3, 4, 5, 6, 7};
    std::unordered_set<std::string> set_string_0 = {"a", "b", "c", "d", "e"};
    std::unordered_set<std::string> set_string_1 = {"c", "d", "e", "f", "g"};

    utility::update_intersection_set(&set_int_0, set_int_1);
    utility::update_intersection_set(&set_string_0, set_string_1);

    EXPECT_EQ(set_int_0.end(), set_int_0.find(1));
    EXPECT_EQ(set_int_0.end(), set_int_0.find(2));
    EXPECT_NE(set_int_0.end(), set_int_0.find(3));
    EXPECT_NE(set_int_0.end(), set_int_0.find(4));
    EXPECT_NE(set_int_0.end(), set_int_0.find(5));
    EXPECT_EQ(set_int_0.end(), set_int_0.find(6));
    EXPECT_EQ(set_int_0.end(), set_int_0.find(7));

    EXPECT_EQ(set_string_0.end(), set_string_0.find("a"));
    EXPECT_EQ(set_string_0.end(), set_string_0.find("b"));
    EXPECT_NE(set_string_0.end(), set_string_0.find("c"));
    EXPECT_NE(set_string_0.end(), set_string_0.find("d"));
    EXPECT_NE(set_string_0.end(), set_string_0.find("e"));
    EXPECT_EQ(set_string_0.end(), set_string_0.find("f"));
    EXPECT_EQ(set_string_0.end(), set_string_0.find("g"));
}

/*****************************************************************************/
TEST_F(TestUnorderedSetUtility, union_set) {
    std::unordered_set<int>         set_int_0    = {1, 2, 3, 4, 5};
    std::unordered_set<int>         set_int_1    = {3, 4, 5, 6, 7};
    std::unordered_set<std::string> set_string_0 = {"a", "b", "c", "d", "e"};
    std::unordered_set<std::string> set_string_1 = {"c", "d", "e", "f", "g"};

    auto union_int = utility::union_set(set_int_0, set_int_1);
    auto union_str = utility::union_set(set_string_0, set_string_1);

    EXPECT_NE(union_int.end(), union_int.find(1));
    EXPECT_NE(union_int.end(), union_int.find(2));
    EXPECT_NE(union_int.end(), union_int.find(3));
    EXPECT_NE(union_int.end(), union_int.find(4));
    EXPECT_NE(union_int.end(), union_int.find(5));
    EXPECT_NE(union_int.end(), union_int.find(6));
    EXPECT_NE(union_int.end(), union_int.find(7));

    EXPECT_NE(union_str.end(), union_str.find("a"));
    EXPECT_NE(union_str.end(), union_str.find("b"));
    EXPECT_NE(union_str.end(), union_str.find("c"));
    EXPECT_NE(union_str.end(), union_str.find("d"));
    EXPECT_NE(union_str.end(), union_str.find("e"));
    EXPECT_NE(union_str.end(), union_str.find("f"));
    EXPECT_NE(union_str.end(), union_str.find("g"));
}

/*****************************************************************************/
TEST_F(TestUnorderedSetUtility, update_union_set) {
    std::unordered_set<int>         set_int_0    = {1, 2, 3, 4, 5};
    std::unordered_set<int>         set_int_1    = {3, 4, 5, 6, 7};
    std::unordered_set<std::string> set_string_0 = {"a", "b", "c", "d", "e"};
    std::unordered_set<std::string> set_string_1 = {"c", "d", "e", "f", "g"};

    utility::update_union_set(&set_int_0, set_int_1);
    utility::update_union_set(&set_string_0, set_string_1);

    EXPECT_NE(set_int_0.end(), set_int_0.find(1));
    EXPECT_NE(set_int_0.end(), set_int_0.find(2));
    EXPECT_NE(set_int_0.end(), set_int_0.find(3));
    EXPECT_NE(set_int_0.end(), set_int_0.find(4));
    EXPECT_NE(set_int_0.end(), set_int_0.find(5));
    EXPECT_NE(set_int_0.end(), set_int_0.find(6));
    EXPECT_NE(set_int_0.end(), set_int_0.find(7));

    EXPECT_NE(set_string_0.end(), set_string_0.find("a"));
    EXPECT_NE(set_string_0.end(), set_string_0.find("b"));
    EXPECT_NE(set_string_0.end(), set_string_0.find("c"));
    EXPECT_NE(set_string_0.end(), set_string_0.find("d"));
    EXPECT_NE(set_string_0.end(), set_string_0.find("e"));
    EXPECT_NE(set_string_0.end(), set_string_0.find("f"));
    EXPECT_NE(set_string_0.end(), set_string_0.find("g"));
}

/*****************************************************************************/
TEST_F(TestUnorderedSetUtility, to_vector) {
    std::unordered_set<int>         set_int    = {1, 2, 3, 4, 5};
    std::unordered_set<std::string> set_string = {"a", "b", "c", "d", "e"};

    auto vector_int    = utility::to_vector(set_int);
    auto vector_string = utility::to_vector(set_string);

    EXPECT_NE(vector_int.end(),
              std::find(vector_int.begin(), vector_int.end(), 1));
    EXPECT_NE(vector_int.end(),
              std::find(vector_int.begin(), vector_int.end(), 2));
    EXPECT_NE(vector_int.end(),
              std::find(vector_int.begin(), vector_int.end(), 3));
    EXPECT_NE(vector_int.end(),
              std::find(vector_int.begin(), vector_int.end(), 4));
    EXPECT_NE(vector_int.end(),
              std::find(vector_int.begin(), vector_int.end(), 5));

    EXPECT_NE(vector_string.end(),
              std::find(vector_string.begin(), vector_string.end(), "a"));
    EXPECT_NE(vector_string.end(),
              std::find(vector_string.begin(), vector_string.end(), "b"));
    EXPECT_NE(vector_string.end(),
              std::find(vector_string.begin(), vector_string.end(), "c"));
    EXPECT_NE(vector_string.end(),
              std::find(vector_string.begin(), vector_string.end(), "d"));
    EXPECT_NE(vector_string.end(),
              std::find(vector_string.begin(), vector_string.end(), "e"));
}

/*****************************************************************************/
TEST_F(TestUnorderedSetUtility, from_vector) {
    std::vector<int>         vector_int    = {1, 2, 2, 4, 5};
    std::vector<std::string> vector_string = {"a", "b", "b", "d", "e"};

    auto set_int    = utility::from_vector(vector_int);
    auto set_string = utility::from_vector(vector_string);

    EXPECT_NE(set_int.end(), std::find(set_int.begin(), set_int.end(), 1));
    EXPECT_NE(set_int.end(), std::find(set_int.begin(), set_int.end(), 2));
    EXPECT_NE(set_int.end(), std::find(set_int.begin(), set_int.end(), 4));
    EXPECT_NE(set_int.end(), std::find(set_int.begin(), set_int.end(), 5));
    EXPECT_EQ(4, static_cast<int>(set_int.size()));

    EXPECT_NE(set_string.end(),
              std::find(set_string.begin(), set_string.end(), "a"));
    EXPECT_NE(set_string.end(),
              std::find(set_string.begin(), set_string.end(), "b"));
    EXPECT_NE(set_string.end(),
              std::find(set_string.begin(), set_string.end(), "d"));
    EXPECT_NE(set_string.end(),
              std::find(set_string.begin(), set_string.end(), "e"));
    EXPECT_EQ(4, static_cast<int>(set_string.size()));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/