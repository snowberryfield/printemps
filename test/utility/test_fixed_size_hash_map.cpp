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
class TestFixedSizeHashMap : public ::testing::Test {
   protected:
    utility::UniformRandom<std::uniform_int_distribution<>, int>
        m_random_integer;
    utility::UniformRandom<std::uniform_int_distribution<>, int>
        m_random_positive_integer;

    virtual void SetUp(void) {
        m_random_integer.setup(-1000, 1000, 0);
        m_random_positive_integer.setup(1, 1000, 0);
    }
    virtual void TearDown() {
        /// nothing to do
    }
    int random_integer(void) {
        return m_random_integer.generate_random();
    }

    int random_positive_integer(void) {
        return m_random_positive_integer.generate_random();
    }
};

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, default_constructor) {
    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        fixed_size_hash_map;

    std::size_t default_bucket_size =
        utility::FixedSizeHashMapConstant::DEFAULT_BUCKET_SIZE;

    EXPECT_EQ(0, static_cast<int>(fixed_size_hash_map.shift_size()));
    EXPECT_EQ(default_bucket_size, fixed_size_hash_map.bucket_size());
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, constructor_with_arg) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", {2, 3});

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 3; j++) {
            unordered_map[&x(i, j)] = (i + 1) * 10 + j;
        }
    }

    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        fixed_size_hash_map(unordered_map,
                            sizeof(model_component::Variable<int, double>));

    EXPECT_EQ(
        (unsigned int)log2(sizeof(model_component::Variable<int, double>)),
        fixed_size_hash_map.shift_size());

    for (const auto& element : unordered_map) {
        EXPECT_EQ(element.second, fixed_size_hash_map.at(element.first));
    }
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, initialize) {
    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        fixed_size_hash_map;

    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", {2, 2});

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            unordered_map[&x(i, j)] = 1.0;
        }
    }
    fixed_size_hash_map.setup(unordered_map,
                              sizeof(model_component::Variable<int, double>));

    fixed_size_hash_map.initialize();

    std::size_t default_bucket_size =
        utility::FixedSizeHashMapConstant::DEFAULT_BUCKET_SIZE;

    EXPECT_EQ(0, static_cast<int>(fixed_size_hash_map.shift_size()));
    EXPECT_EQ(default_bucket_size, fixed_size_hash_map.bucket_size());
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, setup) {
    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        fixed_size_hash_map;

    model::Model<int, double> model;

    auto& x = model.create_variables("x", {10, 20});
    auto& y = model.create_variables("y", {20, 30, 40});

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;

    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 20; j++) {
            unordered_map[&x(i, j)] = random_integer();
        }
    }

    for (int i = 0; i < 20; i++) {
        for (int j = 0; j < 30; j++) {
            for (int k = 0; k < 40; k++) {
                unordered_map[&y(i, j, k)] = random_integer();
            }
        }
    }
    fixed_size_hash_map.setup(unordered_map,
                              sizeof(model_component::Variable<int, double>));

    EXPECT_EQ(
        (unsigned int)log2(sizeof(model_component::Variable<int, double>)),
        fixed_size_hash_map.shift_size());

    /// 10 * 20 + 20 * 30 * 40 = 200 + 24000
    /// 262144 < 24000 * 5(LOAD_FACTOR_MULTIPLIER) < 131072
    std::size_t expected_bucket_size = 131072;
    EXPECT_EQ(expected_bucket_size, fixed_size_hash_map.bucket_size());

    for (const auto& element : unordered_map) {
        EXPECT_EQ(element.second, fixed_size_hash_map.at(element.first));
    }
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, at) {
    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        fixed_size_hash_map;

    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", {3, 3});
    auto&                     z = model.create_variables("z", 1);

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            unordered_map[&x(i, j)] = (i + 1) * 100.0 + j;
        }
    }

    fixed_size_hash_map.setup(unordered_map,
                              sizeof(model_component::Variable<int, double>));

    for (const auto& element : unordered_map) {
        EXPECT_EQ(element.second, fixed_size_hash_map.at(element.first));
    }

    /// Key not in hash map must return 0
    EXPECT_DOUBLE_EQ(0.0, fixed_size_hash_map.at(&z(0)));
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, shift_size) {
    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        fixed_size_hash_map;

    EXPECT_EQ(0, static_cast<int>(fixed_size_hash_map.shift_size()));

    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", {2, 2});

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;
    unordered_map[&x(0, 0)] = 1.0;

    fixed_size_hash_map.setup(unordered_map, 64);
    EXPECT_EQ(6, static_cast<int>(fixed_size_hash_map.shift_size()));
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, bucket_size) {
    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        fixed_size_hash_map;

    EXPECT_EQ(utility::FixedSizeHashMapConstant::DEFAULT_BUCKET_SIZE,
              fixed_size_hash_map.bucket_size());

    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", {10, 10});

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 10; j++) {
            unordered_map[&x(i, j)] = 1.0;
        }
    }

    /// 100 elements * 5 = 500 -> next power of 2 is 512
    fixed_size_hash_map.setup(unordered_map, 64);
    EXPECT_EQ(512u, fixed_size_hash_map.bucket_size());
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, copy_constructor) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", {3, 3});

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            unordered_map[&x(i, j)] = (i + 1) * 10 + j;
        }
    }

    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        original(unordered_map, sizeof(model_component::Variable<int, double>));

    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        copy(original);

    EXPECT_EQ(original.shift_size(), copy.shift_size());
    EXPECT_EQ(original.bucket_size(), copy.bucket_size());

    for (const auto& element : unordered_map) {
        EXPECT_EQ(element.second, copy.at(element.first));
    }
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, copy_assignment_operator) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", {3, 3});

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            unordered_map[&x(i, j)] = (i + 1) * 10 + j;
        }
    }

    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        original(unordered_map, sizeof(model_component::Variable<int, double>));

    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        assigned;
    assigned = original;

    EXPECT_EQ(original.shift_size(), assigned.shift_size());
    EXPECT_EQ(original.bucket_size(), assigned.bucket_size());

    for (const auto& element : unordered_map) {
        EXPECT_EQ(element.second, assigned.at(element.first));
    }

    /// Self assignment
    auto& assigned_ref = assigned;
    assigned           = assigned_ref;
    for (const auto& element : unordered_map) {
        EXPECT_EQ(element.second, assigned.at(element.first));
    }
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, move_constructor) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", {3, 3});

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            unordered_map[&x(i, j)] = (i + 1) * 10 + j;
        }
    }

    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        original(unordered_map, sizeof(model_component::Variable<int, double>));

    auto original_shift_size  = original.shift_size();
    auto original_bucket_size = original.bucket_size();

    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        moved(std::move(original));

    EXPECT_EQ(original_shift_size, moved.shift_size());
    EXPECT_EQ(original_bucket_size, moved.bucket_size());

    for (const auto& element : unordered_map) {
        EXPECT_EQ(element.second, moved.at(element.first));
    }

    /// The moved-from object should be safely reset
    EXPECT_EQ(0, static_cast<int>(original.shift_size()));
    EXPECT_EQ(utility::FixedSizeHashMapConstant::DEFAULT_BUCKET_SIZE,
              original.bucket_size());
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, move_assignment_operator) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", {3, 3});

    std::unordered_map<model_component::Variable<int, double>*, double>
        unordered_map;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            unordered_map[&x(i, j)] = (i + 1) * 10 + j;
        }
    }

    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        original(unordered_map, sizeof(model_component::Variable<int, double>));

    auto original_shift_size  = original.shift_size();
    auto original_bucket_size = original.bucket_size();

    utility::FixedSizeHashMap<model_component::Variable<int, double>*, double>
        assigned;
    assigned = std::move(original);

    EXPECT_EQ(original_shift_size, assigned.shift_size());
    EXPECT_EQ(original_bucket_size, assigned.bucket_size());

    for (const auto& element : unordered_map) {
        EXPECT_EQ(element.second, assigned.at(element.first));
    }

    /// The moved-from object should be safely reset
    EXPECT_EQ(0, static_cast<int>(original.shift_size()));
    EXPECT_EQ(utility::FixedSizeHashMapConstant::DEFAULT_BUCKET_SIZE,
              original.bucket_size());
}

/*****************************************************************************/
TEST_F(TestFixedSizeHashMap, custom_hash_and_default_value) {
    struct CustomStringViewHash {
        inline std::size_t operator()(
            const std::string_view& a_KEY) const noexcept {
            return std::hash<std::string_view>{}(a_KEY);
        }
    };

    std::vector<std::pair<std::string_view, int>> pairs = {
        {"c0", 0}, {"c1", 1}, {"c2", 2}};

    utility::FixedSizeHashMap<std::string_view, int, CustomStringViewHash>
        fixed_size_hash_map(pairs, 1);

    EXPECT_EQ(0, fixed_size_hash_map.at("c0", -1));
    EXPECT_EQ(1, fixed_size_hash_map.at("c1", -1));
    EXPECT_EQ(2, fixed_size_hash_map.at("c2", -1));
    EXPECT_EQ(-1, fixed_size_hash_map.at("not_found", -1));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
