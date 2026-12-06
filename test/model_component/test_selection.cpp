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
class TestSelection : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestSelection, initialize) {
    model_component::Selection<int, double> selection;
    EXPECT_TRUE(selection.variable_ptrs.empty());
    EXPECT_EQ(nullptr, selection.selected_variable_ptr);
    EXPECT_EQ(nullptr, selection.constraint_ptr);
    EXPECT_TRUE(selection.related_constraint_ptrs.empty());
}

/*****************************************************************************/
TEST_F(TestSelection, setup) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    auto&          c = model.create_constraint("sel", x(0) + x(1) + x(2) == 1);

    model_component::Selection<int, double> selection(&c(0));
    EXPECT_EQ(&c(0), selection.constraint_ptr);
    EXPECT_EQ(nullptr, selection.selected_variable_ptr);
    EXPECT_EQ(3u, selection.variable_ptrs.size());
    EXPECT_TRUE(selection.related_constraint_ptrs.empty());

    selection.initialize();
    EXPECT_EQ(nullptr, selection.constraint_ptr);
    EXPECT_TRUE(selection.variable_ptrs.empty());
}

/*****************************************************************************/
TEST_F(TestSelection, setup_related_constraint_ptrs) {
    model::IPModel model;
    auto&          x        = model.create_variables("x", 3, 0, 1);
    auto&          sel_cons = model.create_constraint("sel", x(0) + x(1) + x(2) == 1);
    auto&          c1       = model.create_constraint("c1", x(0) + x(1) <= 1);
    auto&          c2       = model.create_constraint("c2", x(1) + x(2) <= 1);
    auto&          c3       = model.create_constraint("c3", x(0) <= 1);
    c3.disable();

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Off;
    model.builder().build(option, false);

    model_component::Selection<int, double> selection(&sel_cons(0));
    selection.setup_related_constraint_ptrs();

    /// Should exclude self constraint `sel`, deduplicate shared constraints,
    /// and include disabled constraints (`c3`).
    EXPECT_EQ(3u, selection.related_constraint_ptrs.size());
    EXPECT_EQ(selection.related_constraint_ptrs.end(),
              std::find(selection.related_constraint_ptrs.begin(),
                        selection.related_constraint_ptrs.end(), &sel_cons(0)));
    EXPECT_NE(selection.related_constraint_ptrs.end(),
              std::find(selection.related_constraint_ptrs.begin(),
                        selection.related_constraint_ptrs.end(), &c1(0)));
    EXPECT_NE(selection.related_constraint_ptrs.end(),
              std::find(selection.related_constraint_ptrs.begin(),
                        selection.related_constraint_ptrs.end(), &c2(0)));
    EXPECT_NE(selection.related_constraint_ptrs.end(),
              std::find(selection.related_constraint_ptrs.begin(),
                        selection.related_constraint_ptrs.end(), &c3(0)));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
