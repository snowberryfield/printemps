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
class DummyMoveGenerator
    : public neighborhood::AbstractMoveGenerator<int, double> {
   public:
    inline std::uint32_t current_epoch(void) const noexcept {
        return this->m_current_epoch;
    }
    inline const std::vector<std::uint32_t>& collected_epochs(
        void) const noexcept {
        return this->m_collected_epochs;
    }
    inline void set_current_epoch(const std::uint32_t a_EPOCH) noexcept {
        this->m_current_epoch = a_EPOCH;
    }
};

/*****************************************************************************/
class TestAbstractMoveGenerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, initialize) {
    neighborhood::AbstractMoveGenerator<int, double> move_generator;

    EXPECT_TRUE(move_generator.moves().empty());
    EXPECT_TRUE(move_generator.flags().empty());
    EXPECT_FALSE(move_generator.is_enabled());
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, collect_moves) {
    /// The test for this method is omitted.
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, moves) {
    neighborhood::AbstractMoveGenerator<int, double> move_generator;
    std::vector<neighborhood::Move<int, double>>     moves(10);
    move_generator.set_moves(moves);
    EXPECT_EQ(10, static_cast<int>(move_generator.moves().size()));
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, set_moves) {
    /// This test is covered by moves().
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, flags) {
    neighborhood::AbstractMoveGenerator<int, double> move_generator;
    std::vector<short>                               flags(10);
    move_generator.set_flags(flags);
    EXPECT_EQ(10, static_cast<int>(move_generator.flags().size()));
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, set_flags) {
    /// This test is covered by flags().
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, is_enabled) {
    neighborhood::AbstractMoveGenerator<int, double> move_generator;
    EXPECT_FALSE(move_generator.is_enabled());
    move_generator.enable();
    EXPECT_TRUE(move_generator.is_enabled());
    move_generator.disable();
    EXPECT_FALSE(move_generator.is_enabled());
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, enable) {
    /// This test is covered by is_enabled().
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, disable) {
    /// This test is covered by is_enabled().
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, reset_availability) {
    neighborhood::AbstractMoveGenerator<int, double> move_generator;
    std::vector<neighborhood::Move<int, double>>     moves(10);

    move_generator.set_moves(moves);

    for (auto&& move : move_generator.moves()) {
        move.is_available = false;
    }
    move_generator.reset_availability();
    for (const auto& move : move_generator.moves()) {
        EXPECT_TRUE(move.is_available);
    }
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, move_index) {
    DummyMoveGenerator        generator;
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 5, 0, 1);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    // Uninitialized generator: move_index safely returns -1 without crash
    EXPECT_EQ(-1, generator.move_index(&x(0)));
    EXPECT_FALSE(generator.has_move_index(&x(0)));

    // Setup to_move_index for variables x(0), x(1), x(2) with 2 moves per
    // variable
    std::vector<model_component::Variable<int, double>*> variables = {
        &x(0), &x(1), &x(2)};
    generator.setup_to_move_index(variables, 5, 2);

    EXPECT_EQ(0, generator.move_index(&x(0)));
    EXPECT_EQ(2, generator.move_index(&x(1)));
    EXPECT_EQ(4, generator.move_index(&x(2)));
    EXPECT_TRUE(generator.has_move_index(&x(0)));
    EXPECT_TRUE(generator.has_move_index(&x(1)));
    EXPECT_TRUE(generator.has_move_index(&x(2)));

    // Variables not in the generator
    EXPECT_EQ(-1, generator.move_index(&x(3)));
    EXPECT_EQ(-1, generator.move_index(&x(4)));
    EXPECT_FALSE(generator.has_move_index(&x(3)));
    EXPECT_FALSE(generator.has_move_index(&x(4)));
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, advance_epoch) {
    DummyMoveGenerator generator;
    generator.moves().resize(3);
    generator.setup_epochs();

    EXPECT_EQ(0u, generator.current_epoch());
    EXPECT_EQ(3u, generator.collected_epochs().size());
    for (auto epoch : generator.collected_epochs()) {
        EXPECT_EQ(0u, epoch);
    }

    generator.advance_epoch();
    EXPECT_EQ(1u, generator.current_epoch());

    // Wraparound reset test
    generator.set_current_epoch(std::numeric_limits<std::uint32_t>::max());
    generator.advance_epoch();
    EXPECT_EQ(1u, generator.current_epoch());
    for (auto epoch : generator.collected_epochs()) {
        EXPECT_EQ(0u, epoch);
    }
}

/*****************************************************************************/
class TestNeighborhood : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestNeighborhood, enable_default_moves) {
    model::Model<int, double> model;

    auto&                  x = model.create_variables("x", 5, 0, 1);
    [[maybe_unused]] auto& y = model.create_variables("y", 5, 0, 10);
    [[maybe_unused]] auto& z = model.create_variables("z", 5, 0, 1);
    [[maybe_unused]] auto& f = model.create_constraint("f", x.selection());
    x(0)                     = 1;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Larger, false, false, 1);
    x(0).select();
    model.builder().update_derived_components(true, false, 1);

    option::Option option;
    model.neighborhood().setup(&model, option);

    // Verify all default move generators have moves
    EXPECT_GT(model.neighborhood().binary().moves().size(), 0u);
    EXPECT_GT(model.neighborhood().integer().moves().size(), 0u);
    EXPECT_GT(model.neighborhood().selection().moves().size(), 0u);

    // Initially disabled
    EXPECT_FALSE(model.neighborhood().binary().is_enabled());
    EXPECT_FALSE(model.neighborhood().integer().is_enabled());
    EXPECT_FALSE(model.neighborhood().selection().is_enabled());

    // 1. Enable all default moves
    {
        option::NeighborhoodOption neighborhood_option;
        neighborhood_option.is_enabled_binary_move  = true;
        neighborhood_option.is_enabled_integer_move = true;
        neighborhood_option.selection_mode = option::selection_mode::Defined;

        model.neighborhood().enable_default_moves(neighborhood_option);

        EXPECT_TRUE(model.neighborhood().binary().is_enabled());
        EXPECT_TRUE(model.neighborhood().integer().is_enabled());
        EXPECT_TRUE(model.neighborhood().selection().is_enabled());
    }

    // 2. Selectively enable default moves
    {
        model.neighborhood().binary().disable();
        model.neighborhood().integer().disable();
        model.neighborhood().selection().disable();

        option::NeighborhoodOption neighborhood_option;
        neighborhood_option.is_enabled_binary_move  = true;
        neighborhood_option.is_enabled_integer_move = false;
        neighborhood_option.selection_mode          =  //
            option::selection_mode::Off;

        model.neighborhood().enable_default_moves(neighborhood_option);

        EXPECT_TRUE(model.neighborhood().binary().is_enabled());
        EXPECT_FALSE(model.neighborhood().integer().is_enabled());
        EXPECT_FALSE(model.neighborhood().selection().is_enabled());
    }
}

/*****************************************************************************/
TEST_F(TestNeighborhood, remove_moves_on_fixed_variables) {
    model::Model<int, double> model;

    auto&                  x  = model.create_variables("x", 4, -10, 10);
    [[maybe_unused]] auto& c0 = model.create_constraint("c0", x[0] <= x[1]);
    auto&                  c1 = model.create_constraint("c1", x[2] <= x[3]);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto precedence_ptrs = model.reference().constraint_type.precedence_ptrs;

    model.neighborhood().precedence().setup(precedence_ptrs);
    EXPECT_EQ(
        4, static_cast<int>(model.neighborhood().precedence().moves().size()));

    x[0].fix();
    model.neighborhood().remove_moves_on_fixed_variables();

    EXPECT_EQ(
        2, static_cast<int>(model.neighborhood().precedence().moves().size()));
    EXPECT_EQ(&c1[0], model.neighborhood()
                          .precedence()
                          .moves()[0]
                          .bivariable.associated_constraint_ptr);
}

/*****************************************************************************/
TEST_F(TestNeighborhood, update_moves) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 4, 0, 1);
    auto& p = model.create_expression("p", -x(0) + x(1));
    model.minimize(p);

    x(0) = 0;  // obj improvable (flip to 1 decreases -x(0))
    x(1) = 1;  // obj improvable (flip to 0 decreases x(1))
    x(2) = 0;
    x(3) = 1;

    option::Option option;
    option.preprocess.is_enabled_presolve       = false;
    option.neighborhood.is_enabled_binary_move  = true;
    option.neighborhood.is_enabled_integer_move = false;
    model.build(option, false);
    model.neighborhood().setup(&model, option);
    model.neighborhood().enable_default_moves(option.neighborhood);

    model.updater().update();
    model.updater().update_variable_objective_improvabilities();

    // 1. Accept all mode
    model.neighborhood().update_moves(true, false, false);
    EXPECT_EQ(4, static_cast<int>(model.neighborhood().move_ptrs().size()));

    // 2. Accept only objective improvable variables (x(0) and x(1))
    model.neighborhood().update_moves(false, true, false);
    EXPECT_EQ(2, static_cast<int>(model.neighborhood().move_ptrs().size()));

    // 3. Global search
    model.neighborhood().update_moves(false, true, false, true);
    EXPECT_GE(static_cast<int>(model.neighborhood().move_ptrs().size()), 2);
}

/*****************************************************************************/
TEST_F(TestNeighborhood, setup_cache_parameters) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 4, 0, 1);
    model.minimize(x(0) + x(1) + x(2) + x(3));
    model.create_constraint("c0", x(0) + x(1) >= 1);
    model.create_constraint("c1", x(2) + x(3) >= 1);

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.25;
    model.build(option, false);
    model.neighborhood().setup(&model, option);

    EXPECT_TRUE(model.neighborhood().is_cache_enabled());
    EXPECT_EQ(evaluation_cache::EvaluationCacheDisabledReason::None,
              model.neighborhood().cache_disabled_reason());

    model.neighborhood().reset_cache();
    const auto& CONST_NEIGHBORHOOD = model.neighborhood();
    EXPECT_EQ(model.neighborhood().evaluation_cache().number_of_moves(),
              CONST_NEIGHBORHOOD.evaluation_cache().number_of_moves());

    neighborhood::Move<int, double> move;
    move.as_general();
    move.general.alterations.emplace_back(&x(0), 1);
    EXPECT_NO_THROW(model.neighborhood().invalidate_cache(move, 2));

    model.neighborhood().setup_cache_parameters(false, 20000000, 0.25, 0.25,
                                                0.50);
    EXPECT_FALSE(model.neighborhood().is_cache_enabled());
    EXPECT_EQ(evaluation_cache::EvaluationCacheDisabledReason::OptionDisabled,
              model.neighborhood().cache_disabled_reason());
    EXPECT_TRUE(model.neighborhood().cache_disabled_reason_detail().empty());
    EXPECT_FALSE(model.neighborhood().cache_disabled_reason_message().empty());
}

/*****************************************************************************/
TEST_F(TestNeighborhood, reset_cache) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, is_cache_enabled) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, cache_disabled_reason) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, cache_disabled_reason_detail) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, cache_disabled_reason_message) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, invalidate_cache) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, evaluation_cache) {
    /// This test is covered by setup_cache_parameters().
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/