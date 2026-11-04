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
class TestDuplicatedConstraintRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, LABEL) {
    EXPECT_EQ("duplicated constraint",
              std::string(
                  preprocess::DuplicatedConstraintRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, setup) {
    model::Model<int, double>                            model;
    preprocess::DuplicatedConstraintRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, initialize) {
    model::Model<int, double>                            model;
    preprocess::DuplicatedConstraintRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, run) {
    model::Model<int, double> model;
    auto                     &x  = model.create_variables("x", 4, 0, 10);
    auto                     &c0 = model.create_constraint("c0", 2 * x(0) + x(1) == 10);
    auto                     &c1 = model.create_constraint("c1", 2 * x(0) + x(1) == 10);

    model.builder().update_derived_components();

    preprocess::DuplicatedConstraintRemover<int, double> remover(&model);
    const auto RESULT = remover.run(false);

    EXPECT_EQ(1, RESULT.number_of_disabled_constraints);
    EXPECT_TRUE(c0.is_enabled());
    EXPECT_FALSE(c1.is_enabled());
}

/*****************************************************************************/
class TestImplicitEqualityConstraintExtractor : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, LABEL) {
    EXPECT_EQ("implicit equality constraint",
              std::string(preprocess::ImplicitEqualityConstraintExtractor<
                          int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, setup) {
    model::Model<int, double>                                   model;
    preprocess::ImplicitEqualityConstraintExtractor<int, double> extractor;
    extractor.setup(&model);
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, initialize) {
    model::Model<int, double>                                   model;
    preprocess::ImplicitEqualityConstraintExtractor<int, double> extractor(
        &model);
    extractor.initialize();
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, run) {
    model::Model<int, double> model;
    auto                     &x  = model.create_variables("x", 4, -10, 10);
    auto                     &c0 = model.create_constraint("c0", x(0) + x(1) <= 10);
    auto                     &c1 = model.create_constraint("c1", x(0) + x(1) >= 10);

    model.builder().update_derived_components();

    preprocess::ImplicitEqualityConstraintExtractor<int, double> extractor(
        &model);
    const auto RESULT = extractor.run(false);

    EXPECT_EQ(1, RESULT.number_of_disabled_constraints);
    EXPECT_FALSE(c0.is_enabled());
    EXPECT_FALSE(c1.is_enabled());
}

/*****************************************************************************/
class TestRedundantSetConstraintRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, LABEL) {
    EXPECT_EQ(
        "redundant set constraint",
        std::string(
            preprocess::RedundantSetConstraintRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, setup) {
    model::Model<int, double>                              model;
    preprocess::RedundantSetConstraintRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, initialize) {
    model::Model<int, double>                              model;
    preprocess::RedundantSetConstraintRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, run) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 10, 0, 1);

    model.create_constraint("c0", x(0) + x(1) == 1);
    model.create_constraint("c1", x.selection());

    model.builder().update_derived_components();

    preprocess::RedundantSetConstraintRemover<int, double> remover(&model);
    const auto RESULT = remover.run(false);

    EXPECT_EQ(8, RESULT.number_of_fixed_variables);
    EXPECT_EQ(1, RESULT.number_of_disabled_constraints);
}

/*****************************************************************************/
class TestRedundantSetVariableRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, LABEL) {
    EXPECT_EQ("redundant set variable",
              std::string(
                  preprocess::RedundantSetVariableRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, setup) {
    model::Model<int, double>                            model;
    preprocess::RedundantSetVariableRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, initialize) {
    model::Model<int, double>                            model;
    preprocess::RedundantSetVariableRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 9, 0, 1);
    auto &g = model.create_constraints("g", 9);

    g(0) = x(0) + x(1) + x(2) <= 1;
    g(1) = x(0) + x(1) + x(2) == 1;
    g(2) = x(0) + x(1) + x(2) >= 1;
    g(3) = x(3) + x(4) + x(5) <= 1;
    g(4) = x(3) + x(4) + x(5) == 1;
    g(5) = x(3) + x(4) + x(5) >= 1;
    g(6) = x(6) + x(7) + x(8) <= 1;
    g(7) = x(6) + x(7) + x(8) == 1;
    g(8) = x(6) + x(7) + x(8) >= 1;

    model.minimize(x(0) + x(1) + x(2)        //
                   + x(3) - x(4) - 2 * x(5)  //
                   + x(6) + x(7) + 2 * x(8));

    model.builder().update_derived_components();

    preprocess::RedundantSetVariableRemover<int, double> remover(&model);
    remover.run(false);

    EXPECT_TRUE(x(3).is_fixed());
    EXPECT_TRUE(x(4).is_fixed());
    EXPECT_TRUE(x(8).is_fixed());
}

/*****************************************************************************/
class TestPrecedenceFixedVariableRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, LABEL) {
    EXPECT_EQ(
        "precedence constraint",
        std::string(
            preprocess::PrecedenceFixedVariableRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, setup) {
    model::Model<int, double>                              model;
    preprocess::PrecedenceFixedVariableRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, initialize) {
    model::Model<int, double>                              model;
    preprocess::PrecedenceFixedVariableRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 4, 0, 1);
    model.create_constraint("g_0", x(0) + x(1) + x(2) + x(3) <= 1);
    model.create_constraint("g_1", x(0) <= x(1));

    model.builder().update_derived_components();

    preprocess::PrecedenceFixedVariableRemover<int, double> remover(&model);
    remover.run(false);

    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(0, x(0).value());
}

/*****************************************************************************/
class TestSmallGroupFixedVariableRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, LABEL) {
    EXPECT_EQ(
        "small group enumeration",
        std::string(
            preprocess::SmallGroupFixedVariableRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, setup) {
    model::Model<int, double>                              model;
    preprocess::SmallGroupFixedVariableRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, initialize) {
    model::Model<int, double>                              model;
    preprocess::SmallGroupFixedVariableRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("g_0", x(0) + x(1) <= 1);

    model.builder().update_derived_components();

    std::vector<model_component::ConstraintGroup<int, double>>
        small_constraint_groups;
    model_component::ConstraintGroup<int, double> group;
    group.solutions.push_back({{&x(0), 0}, {&x(1), 0}});
    group.solutions.push_back({{&x(0), 0}, {&x(1), 1}});
    small_constraint_groups.push_back(group);

    preprocess::SmallGroupFixedVariableRemover<int, double> remover(&model);
    remover.run(small_constraint_groups, false);

    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(0, x(0).value());
    EXPECT_FALSE(x(1).is_fixed());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
