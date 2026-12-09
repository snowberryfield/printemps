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
TEST(TestPrinter, constructor) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestPrinter, initialize) {
    model_handler::Printer<int, double> printer;
    EXPECT_NO_THROW(printer.initialize());
}

/*****************************************************************************/
TEST(TestPrinter, setup) {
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
TEST(TestPrinter, print_size_summary) {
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

    EXPECT_NE(std::string::npos, OUTPUT.find("________"));
    EXPECT_NE(std::string::npos, OUTPUT.find("Number of variables:"));
    EXPECT_NE(std::string::npos, OUTPUT.find("Number of constraints:"));

    testing::internal::CaptureStdout();
    printer.print_size_summary(false);
    const std::string OUTPUT_WITHOUT_TOP_LINE =
        testing::internal::GetCapturedStdout();

    EXPECT_EQ(std::string::npos, OUTPUT_WITHOUT_TOP_LINE.find("________"));
    EXPECT_NE(std::string::npos,
              OUTPUT_WITHOUT_TOP_LINE.find("Number of variables:"));
    EXPECT_NE(std::string::npos,
              OUTPUT_WITHOUT_TOP_LINE.find("Number of constraints:"));
}

/*****************************************************************************/
TEST(TestPrinter, print_number_of_variables) {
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
TEST(TestPrinter, print_number_of_constraints) {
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
