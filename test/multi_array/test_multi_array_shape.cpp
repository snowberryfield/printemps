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
TEST(TestMultiArrayShape, direct_instantiation) {
    /// Scalar
    multi_array::MultiArrayShape shape_0(10);
    EXPECT_EQ(10, shape_0.index());
    EXPECT_EQ(1UL, shape_0.shape().size());
    EXPECT_EQ(1, shape_0.shape()[0]);
    EXPECT_EQ(1, shape_0.strides()[0]);
    EXPECT_EQ(1, shape_0.number_of_dimensions());
    EXPECT_EQ(1, shape_0.number_of_elements());
    EXPECT_EQ(0, shape_0.flat_index({0}));
    EXPECT_EQ(0, shape_0.multi_dimensional_index(0)[0]);
    EXPECT_EQ("", shape_0.indices_label(0));

    /// One-dimensional
    multi_array::MultiArrayShape shape_1(20, 5);
    EXPECT_EQ(20, shape_1.index());
    EXPECT_EQ(1UL, shape_1.shape().size());
    EXPECT_EQ(5, shape_1.shape()[0]);
    EXPECT_EQ(1, shape_1.strides()[0]);
    EXPECT_EQ(1, shape_1.number_of_dimensions());
    EXPECT_EQ(5, shape_1.number_of_elements());
    EXPECT_EQ(3, shape_1.flat_index({3}));
    EXPECT_EQ(3, shape_1.multi_dimensional_index(3)[0]);
    EXPECT_EQ("[3]", shape_1.indices_label(3));

    /// Two-dimensional
    multi_array::MultiArrayShape shape_2(30, {2, 3});
    EXPECT_EQ(30, shape_2.index());
    EXPECT_EQ(2, shape_2.number_of_dimensions());
    EXPECT_EQ(6, shape_2.number_of_elements());
    EXPECT_EQ(3, shape_2.strides()[0]);
    EXPECT_EQ(1, shape_2.strides()[1]);
    EXPECT_EQ(5, shape_2.flat_index({1, 2}));
    auto multi_index_2 = shape_2.multi_dimensional_index(5);
    EXPECT_EQ(1, multi_index_2[0]);
    EXPECT_EQ(2, multi_index_2[1]);
    EXPECT_EQ("[1, 2]", shape_2.indices_label(5));

    /// Negative dimension
    EXPECT_THROW(multi_array::MultiArrayShape(0, -1), std::runtime_error);
    EXPECT_THROW(multi_array::MultiArrayShape(0, std::vector<int>{2, -3}),
                 std::runtime_error);
}

/*****************************************************************************/
TEST(TestMultiArrayShape, scalar_create_instance) {
    /**
     * VariableProxy delegates shape management to MultiArrayShape.
     */
    model::Model<int, double> model;
    auto&                     variable_proxy = model.create_variable("x");
    EXPECT_EQ(0, variable_proxy.index());
    EXPECT_EQ(1, variable_proxy.shape()[0]);
    EXPECT_EQ(1, variable_proxy.strides()[0]);
    EXPECT_EQ(1, variable_proxy.number_of_dimensions());
    EXPECT_EQ(1, variable_proxy.number_of_elements());
}

/*****************************************************************************/
TEST(TestMultiArrayShape, one_dimensional_create_instance) {
    model::Model<int, double> model;

    auto& variable_proxy = model.create_variables("x", 2);
    EXPECT_EQ(0, variable_proxy.index());
    EXPECT_EQ(2, variable_proxy.shape()[0]);
    EXPECT_EQ(1, variable_proxy.strides()[0]);
    EXPECT_EQ(1, variable_proxy.number_of_dimensions());
    EXPECT_EQ(2, variable_proxy.number_of_elements());
}

/*****************************************************************************/
TEST(TestMultiArrayShape, two_dimensional_create_instance) {
    model::Model<int, double> model;
    auto& variable_proxy = model.create_variables("x", {2, 3});
    EXPECT_EQ(0, variable_proxy.index());
    EXPECT_EQ(2, variable_proxy.shape()[0]);
    EXPECT_EQ(3, variable_proxy.shape()[1]);
    EXPECT_EQ(3, variable_proxy.strides()[0]);
    EXPECT_EQ(1, variable_proxy.strides()[1]);
    EXPECT_EQ(2, variable_proxy.number_of_dimensions());
    EXPECT_EQ(2 * 3, variable_proxy.number_of_elements());
}

/*****************************************************************************/
TEST(TestMultiArrayShape, three_dimensional_create_instance) {
    model::Model<int, double> model;
    auto& variable_proxy = model.create_variables("x", {2, 3, 4});
    EXPECT_EQ(0, variable_proxy.index());
    EXPECT_EQ(2, variable_proxy.shape()[0]);
    EXPECT_EQ(3, variable_proxy.shape()[1]);
    EXPECT_EQ(4, variable_proxy.shape()[2]);
    EXPECT_EQ(12, variable_proxy.strides()[0]);
    EXPECT_EQ(4, variable_proxy.strides()[1]);
    EXPECT_EQ(1, variable_proxy.strides()[2]);
    EXPECT_EQ(3, variable_proxy.number_of_dimensions());
    EXPECT_EQ(2 * 3 * 4, variable_proxy.number_of_elements());
}

/*****************************************************************************/
TEST(TestMultiArrayShape, four_dimensional_create_instance) {
    model::Model<int, double> model;
    auto& variable_proxy = model.create_variables("x", {2, 3, 4, 5});
    EXPECT_EQ(0, variable_proxy.index());
    EXPECT_EQ(2, variable_proxy.shape()[0]);
    EXPECT_EQ(3, variable_proxy.shape()[1]);
    EXPECT_EQ(4, variable_proxy.shape()[2]);
    EXPECT_EQ(5, variable_proxy.shape()[3]);
    EXPECT_EQ(60, variable_proxy.strides()[0]);
    EXPECT_EQ(20, variable_proxy.strides()[1]);
    EXPECT_EQ(5, variable_proxy.strides()[2]);
    EXPECT_EQ(1, variable_proxy.strides()[3]);
    EXPECT_EQ(4, variable_proxy.number_of_dimensions());
    EXPECT_EQ(2 * 3 * 4 * 5, variable_proxy.number_of_elements());
}

/*****************************************************************************/
TEST(TestMultiArrayShape, overflow_dimension_product_rejected) {
    multi_array::MultiArrayShape shape;
    EXPECT_THROW(shape.setup(0, {65536, 65536}), std::runtime_error);
    EXPECT_THROW(shape.setup(0, {46341, 46341}), std::runtime_error);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
