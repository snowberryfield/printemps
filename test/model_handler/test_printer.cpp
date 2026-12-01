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
class TestPrinter : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestPrinter, constructor) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestPrinter, initialize) {
    model_handler::Printer<int, double> printer;
    EXPECT_NO_THROW(printer.initialize());
}

/*****************************************************************************/
TEST_F(TestPrinter, setup) {
    model::IPModel model;
    auto          &x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    model_handler::Printer<int, double> printer(&model);
    EXPECT_NO_THROW(printer.setup(&model));
}

/*****************************************************************************/
TEST_F(TestPrinter, print_size_summary) {
    model::IPModel model;
    auto          &x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    model_handler::Printer<int, double> printer(&model);
    testing::internal::CaptureStdout();
    printer.print_size_summary();
    const std::string OUTPUT = testing::internal::GetCapturedStdout();

    EXPECT_NE(std::string::npos, OUTPUT.find("Number of variables:"));
    EXPECT_NE(std::string::npos, OUTPUT.find("Number of constraints:"));
}

/*****************************************************************************/
TEST_F(TestPrinter, print_number_of_variables) {
    model::IPModel model;
    auto          &x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    model_handler::Printer<int, double> printer(&model);
    testing::internal::CaptureStdout();
    printer.print_number_of_variables();
    const std::string OUTPUT = testing::internal::GetCapturedStdout();

    EXPECT_NE(std::string::npos, OUTPUT.find("Number of variables  :"));
    EXPECT_NE(std::string::npos, OUTPUT.find("Binary:"));
}

/*****************************************************************************/
TEST_F(TestPrinter, print_number_of_constraints) {
    model::IPModel model;
    auto          &x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    model_handler::Printer<int, double> printer(&model);
    testing::internal::CaptureStdout();
    printer.print_number_of_constraints();
    const std::string OUTPUT = testing::internal::GetCapturedStdout();

    EXPECT_NE(std::string::npos, OUTPUT.find("Number of constraints:"));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
