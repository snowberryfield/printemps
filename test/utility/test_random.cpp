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
TEST(TestRandomUtility, seed) {
    utility::UniformRandom<std::uniform_int_distribution<>, int>
        random_integer_generator_1;
    utility::UniformRandom<std::uniform_int_distribution<>, int>
        random_integer_generator_2;

    random_integer_generator_1.setup(-100, 100, 0);
    random_integer_generator_2.setup(-100, 100, 0);

    /// seed = 1
    random_integer_generator_1.seed(1);
    random_integer_generator_2.seed(1);

    {
        std::vector<int> random_integers_1;
        std::vector<int> random_integers_2;

        for (int i = 0; i < 100000; i++) {
            random_integers_1.push_back(
                random_integer_generator_1.generate_random());
            random_integers_2.push_back(
                random_integer_generator_2.generate_random());
        }

        for (int i = 0; i < 100000; i++) {
            EXPECT_EQ(0, random_integers_1[i] - random_integers_2[i]);
        }
    }

    /// seed = 2
    random_integer_generator_1.seed(2);
    random_integer_generator_2.seed(2);
    {
        std::vector<int> random_integers_1;
        std::vector<int> random_integers_2;

        for (int i = 0; i < 100000; i++) {
            random_integers_1.push_back(
                random_integer_generator_1.generate_random());
            random_integers_2.push_back(
                random_integer_generator_2.generate_random());
        }

        for (int i = 0; i < 100000; i++) {
            EXPECT_EQ(0, random_integers_1[i] - random_integers_2[i]);
        }
    }

    /// Different seeds produce different sequences
    random_integer_generator_1.seed(1);
    random_integer_generator_2.seed(2);
    {
        bool is_different = false;
        for (int i = 0; i < 100; i++) {
            if (random_integer_generator_1.generate_random() !=
                random_integer_generator_2.generate_random()) {
                is_different = true;
                break;
            }
        }
        EXPECT_TRUE(is_different);
    }
}

/*****************************************************************************/
TEST(TestRandomUtility, generate_random) {
    utility::UniformRandom<std::uniform_int_distribution<>, int>
        random_integer_generator;
    utility::UniformRandom<std::uniform_int_distribution<>, int>
        random_positive_integer_generator;

    random_integer_generator.setup(-100, 100, 0);
    random_positive_integer_generator.setup(1, 100, 0);

    std::vector<int> random_integers;
    std::vector<int> random_positive_integers;

    for (int i = 0; i < 100000; i++) {
        random_integers.push_back(random_integer_generator.generate_random());
        random_positive_integers.push_back(
            random_positive_integer_generator.generate_random());
    }

    EXPECT_EQ(-100, utility::min(random_integers));
    EXPECT_EQ(100, utility::max(random_integers));

    EXPECT_EQ(1, utility::min(random_positive_integers));
    EXPECT_EQ(100, utility::max(random_positive_integers));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
