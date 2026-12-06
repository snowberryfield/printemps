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
TEST_F(TestAbstractMoveGenerator, set_moves) {
    /// This test is covered by moves().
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
TEST_F(TestAbstractMoveGenerator, moves) {
    neighborhood::AbstractMoveGenerator<int, double> move_generator;
    std::vector<neighborhood::Move<int, double>>     moves(10);
    move_generator.set_moves(moves);
    EXPECT_EQ(10, static_cast<int>(move_generator.moves().size()));
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, flags) {
    neighborhood::AbstractMoveGenerator<int, double> move_generator;
    std::vector<short>                               flags(10);
    move_generator.set_flags(flags);
    EXPECT_EQ(10, static_cast<int>(move_generator.flags().size()));
}

/*****************************************************************************/
TEST_F(TestAbstractMoveGenerator, related_move_indices) {
    neighborhood::AbstractMoveGenerator<int, double> generator;
    auto variable = model_component::Variable<int, double>::create_instance();
    variable.set_global_index(5);
    EXPECT_TRUE(generator.related_move_indices(&variable).empty());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/