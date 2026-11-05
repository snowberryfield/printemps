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
class TestFlippableVariablePairExtractor : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestFlippableVariablePairExtractor, LABEL) {
    EXPECT_EQ(
        "Flippable Variable Pair Extractor",
        (preprocess::FlippableVariablePairExtractor<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestFlippableVariablePairExtractor, extract) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    auto &c1 = model.create_constraint("c1", x(0) + x(1) <= 1);
    auto &c2 = model.create_constraint("c2", x(0) + x(1) >= 1);
    c1(0).set_name("c1");
    c2(0).set_name("c2");

    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    preprocess::FlippableVariablePairExtractor<int, double> extractor(&model);
    const auto PAIRS = extractor.extract(2, false, 1);

    EXPECT_EQ(1, static_cast<int>(PAIRS.size()));
    const bool HAS_PAIR =
        (PAIRS[0].variable_ptr_first == &x(0) &&
         PAIRS[0].variable_ptr_second == &x(1)) ||
        (PAIRS[0].variable_ptr_first == &x(1) &&
         PAIRS[0].variable_ptr_second == &x(0));
    EXPECT_TRUE(HAS_PAIR);
    EXPECT_EQ(2, PAIRS[0].number_of_common_elements);
    EXPECT_DOUBLE_EQ(1.0, PAIRS[0].overlap_rate);
}

/*****************************************************************************/
TEST_F(TestFlippableVariablePairExtractor, format_message) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    preprocess::FlippableVariablePair<int, double> pair(&x(0), &x(1), 2, 1.0);

    preprocess::FlippableVariablePairExtractor<int, double> extractor(&model);
    EXPECT_EQ(
        "Detect flippable pair: (x_0, x_1) (overlap: 1.000000, common: 2)",
        extractor.format_message(pair));
}

/*****************************************************************************/
TEST_F(TestFlippableVariablePairExtractor, print) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    preprocess::FlippableVariablePairExtractorResult<int, double> result;
    result.pairs.push_back({&x(0), &x(1), 2, 1.0});

    preprocess::FlippableVariablePairExtractor<int, double> extractor(&model);
    extractor.print(result);
}

/*****************************************************************************/
TEST_F(TestFlippableVariablePairExtractor, run) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    auto &c1 = model.create_constraint("c1", x(0) + x(1) <= 1);
    auto &c2 = model.create_constraint("c2", x(0) + x(1) >= 1);
    c1(0).set_name("c1");
    c2(0).set_name("c2");

    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    preprocess::FlippableVariablePairExtractor<int, double> extractor(&model);
    const auto RESULT = extractor.run(2, false, false, 1);

    EXPECT_EQ(1, static_cast<int>(RESULT.pairs.size()));
}

/*****************************************************************************/
TEST_F(TestFlippableVariablePairExtractor, write_pairs) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    auto &c1 = model.create_constraint("c1", x(0) + x(1) <= 1);
    auto &c2 = model.create_constraint("c2", x(0) + x(1) >= 1);
    c1(0).set_name("c1");
    c2(0).set_name("c2");

    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    preprocess::FlippableVariablePairExtractor<int, double> extractor(&model);
    const auto RESULT = extractor.run(2, false, false, 1);

    const std::string FILE_NAME = "tmp_pairs.txt";
    extractor.write_pairs(FILE_NAME, RESULT);

    std::ifstream ifs(FILE_NAME);
    EXPECT_TRUE(ifs.is_open());
    std::string line;
    std::getline(ifs, line);
    EXPECT_FALSE(line.empty());
    ifs.close();
    std::remove(FILE_NAME.c_str());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
