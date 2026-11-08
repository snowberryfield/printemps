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
class TestDenseIndexMap : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestDenseIndexMap, initialize) {
    utility::DenseIndexMap<model_component::Variable<int, double>> dense_map;

    EXPECT_TRUE(dense_map.empty());
    EXPECT_EQ(0, dense_map.size());
}

/*****************************************************************************/
TEST_F(TestDenseIndexMap, size) {
    /// This method is tested in insert().
}

/*****************************************************************************/
TEST_F(TestDenseIndexMap, empty) {
    /// This method is tested in insert().
}

/*****************************************************************************/
TEST_F(TestDenseIndexMap, insert) {
    utility::DenseIndexMap<model_component::Variable<int, double>> dense_map(5);

    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();
    auto variable_2 = model_component::Variable<int, double>::create_instance();

    variable_0.set_global_index(0);
    variable_1.set_global_index(2);
    variable_2.set_global_index(6);  // out of initial size 5, should auto-resize

    EXPECT_FALSE(dense_map.contains_first(&variable_0));
    EXPECT_FALSE(dense_map.contains_first(&variable_1));
    EXPECT_FALSE(dense_map.contains_first(&variable_2));

    dense_map.insert(&variable_0, 0);
    dense_map.insert(&variable_1, 1);
    dense_map.insert(&variable_2, 2);

    EXPECT_EQ(3, dense_map.size());
    EXPECT_FALSE(dense_map.empty());

    EXPECT_TRUE(dense_map.contains_first(&variable_0));
    EXPECT_TRUE(dense_map.contains_first(&variable_1));
    EXPECT_TRUE(dense_map.contains_first(&variable_2));

    EXPECT_TRUE(dense_map.contains_second(0));
    EXPECT_TRUE(dense_map.contains_second(1));
    EXPECT_TRUE(dense_map.contains_second(2));
    EXPECT_FALSE(dense_map.contains_second(3));
    EXPECT_FALSE(dense_map.contains_second(-1));

    EXPECT_EQ(0, dense_map.forward_at(&variable_0));
    EXPECT_EQ(1, dense_map.forward_at(&variable_1));
    EXPECT_EQ(2, dense_map.forward_at(&variable_2));

    EXPECT_EQ(&variable_0, dense_map.reverse_at(0));
    EXPECT_EQ(&variable_1, dense_map.reverse_at(1));
    EXPECT_EQ(&variable_2, dense_map.reverse_at(2));

    EXPECT_EQ(3u, dense_map.dense_to_ptrs().size());
    EXPECT_EQ(&variable_0, dense_map.dense_to_ptrs()[0]);
    EXPECT_EQ(&variable_1, dense_map.dense_to_ptrs()[1]);
    EXPECT_EQ(&variable_2, dense_map.dense_to_ptrs()[2]);
}

/*****************************************************************************/
TEST_F(TestDenseIndexMap, forward_at) {
    /// This method is tested in insert().
}

/*****************************************************************************/
TEST_F(TestDenseIndexMap, reverse_at) {
    /// This method is tested in insert().
}

/*****************************************************************************/
TEST_F(TestDenseIndexMap, contains_first) {
    /// This method is tested in insert().
}

/*****************************************************************************/
TEST_F(TestDenseIndexMap, contains_second) {
    /// This method is tested in insert().
}

/*****************************************************************************/
TEST_F(TestDenseIndexMap, dense_to_ptrs) {
    /// This method is tested in insert().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
