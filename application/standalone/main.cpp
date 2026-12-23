/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#define _PRINTEMPS_STYLING
#include <iostream>
#include <printemps.h>
int main(const int argc, const char* argv[]) {
    try {
        return printemps::standalone::Standalone(argc, argv).run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
/*****************************************************************************/
// END
/*****************************************************************************/
