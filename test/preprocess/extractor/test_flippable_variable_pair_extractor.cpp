/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>
#include "common/scoped_working_directory.h"

namespace {
using namespace printemps;

/*****************************************************************************/
TEST(TestFlippableVariablePairExtractor, extract) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    auto& c1 = model.create_constraint("c1", x(0) + x(1) <= 1);
    auto& c2 = model.create_constraint("c2", x(0) + x(1) >= 1);
    c1(0).set_name("c1");
    c2(0).set_name("c2");

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::FlippableVariablePairExtractor<int, double> extractor(&model);
    const auto PAIRS = extractor.extract(2, false, 1);

    EXPECT_EQ(1, static_cast<int>(PAIRS.size()));
    const bool HAS_PAIR = (PAIRS[0].variable_ptr_first == &x(0) &&
                           PAIRS[0].variable_ptr_second == &x(1)) ||
                          (PAIRS[0].variable_ptr_first == &x(1) &&
                           PAIRS[0].variable_ptr_second == &x(0));
    EXPECT_TRUE(HAS_PAIR);
    EXPECT_EQ(2, PAIRS[0].number_of_common_elements);
    EXPECT_DOUBLE_EQ(1.0, PAIRS[0].overlap_rate);
}

/*****************************************************************************/
TEST(TestFlippableVariablePairExtractor, format_message) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    preprocess::FlippableVariablePair<int, double> pair(&x(0), &x(1), 2, 1.0);

    preprocess::FlippableVariablePairExtractor<int, double> extractor(&model);
    EXPECT_EQ(
        "Detect flippable pair: (x_0, x_1) (overlap: 1.000000, common: 2)",
        extractor.format_message(pair));
}

/*****************************************************************************/
TEST(TestFlippableVariablePairExtractor, write_pairs) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    auto& c1 = model.create_constraint("c1", x(0) + x(1) <= 1);
    auto& c2 = model.create_constraint("c2", x(0) + x(1) >= 1);
    c1(0).set_name("c1");
    c2(0).set_name("c2");

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::FlippableVariablePairExtractor<int, double> extractor(&model);
    const auto RESULT = extractor.run(2, false, false, 1);

    test_utility::ScopedWorkingDirectory working_directory;
    const std::string FILE_NAME = working_directory.path("pairs.txt");
    extractor.write_pairs(FILE_NAME, RESULT);

    std::ifstream input_file_stream(FILE_NAME);
    EXPECT_TRUE(input_file_stream.is_open());
    std::string line;
    std::getline(input_file_stream, line);
    EXPECT_FALSE(line.empty());
    input_file_stream.close();
}

/*****************************************************************************/
TEST(TestFlippableVariablePairExtractor, run) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    auto& c1 = model.create_constraint("c1", x(0) + x(1) <= 1);
    auto& c2 = model.create_constraint("c2", x(0) + x(1) >= 1);
    c1(0).set_name("c1");
    c2(0).set_name("c2");

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::FlippableVariablePairExtractor<int, double> extractor(&model);
    const auto RESULT = extractor.run(2, false, false, 1);

    EXPECT_EQ(1, static_cast<int>(RESULT.pairs.size()));
}

/*****************************************************************************/
TEST(TestFlippableVariablePairExtractor, LABEL) {
    EXPECT_EQ("Flippable Variable Pair Extractor",
              (preprocess::FlippableVariablePairExtractor<int, double>::LABEL));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
