/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_TEST_COMMON_SCOPED_WORKING_DIRECTORY_H__
#define PRINTEMPS_TEST_COMMON_SCOPED_WORKING_DIRECTORY_H__

#include <gtest/gtest.h>
#include <atomic>
#include <cctype>
#include <filesystem>
#include <string>
#include <system_error>

#ifndef PRINTEMPS_TEST_WORK_DIRECTORY
#define PRINTEMPS_TEST_WORK_DIRECTORY "./work"
#endif

namespace printemps::test_utility {

/*****************************************************************************/
class ScopedWorkingDirectory {
   private:
    std::filesystem::path m_directory;
    std::filesystem::path m_original_directory;

    /*************************************************************************/
    inline static std::string sanitize(const std::string& a_INPUT) {
        std::string result;
        result.reserve(a_INPUT.size());
        for (const char character : a_INPUT) {
            if (std::isalnum(static_cast<unsigned char>(character)) ||
                character == '_' || character == '-') {
                result.push_back(character);
            } else {
                result.push_back('_');
            }
        }
        return result;
    }

    /*************************************************************************/
    inline static std::string make_directory_name(void) {
        static std::atomic<unsigned long long> counter{0};
        const auto  INDEX = counter.fetch_add(1, std::memory_order_relaxed);
        const auto* TEST_INFORMATION_PTR =
            ::testing::UnitTest::GetInstance()->current_test_info();
        if (TEST_INFORMATION_PTR != nullptr) {
            return sanitize(
                       std::string(TEST_INFORMATION_PTR->test_suite_name()) +
                       "_" + std::string(TEST_INFORMATION_PTR->name())) +
                   "_" + std::to_string(INDEX);
        }
        return "test_work_" + std::to_string(INDEX);
    }

   public:
    /*************************************************************************/
    inline ScopedWorkingDirectory(void)
        : m_directory(std::filesystem::path(PRINTEMPS_TEST_WORK_DIRECTORY) /
                      make_directory_name()),
          m_original_directory(std::filesystem::current_path()) {
        std::error_code error_code;
        std::filesystem::remove_all(m_directory, error_code);
        std::filesystem::create_directories(m_directory);
        std::filesystem::current_path(m_directory);
    }

    ScopedWorkingDirectory(const ScopedWorkingDirectory&)            = delete;
    ScopedWorkingDirectory& operator=(const ScopedWorkingDirectory&) = delete;
    ScopedWorkingDirectory(ScopedWorkingDirectory&&)                 = delete;
    ScopedWorkingDirectory& operator=(ScopedWorkingDirectory&&)      = delete;

    /*************************************************************************/
    inline ~ScopedWorkingDirectory(void) noexcept {
        std::error_code error_code;
        std::filesystem::current_path(m_original_directory, error_code);
        std::filesystem::remove_all(m_directory, error_code);
    }

    /*************************************************************************/
    inline const std::filesystem::path& directory(void) const noexcept {
        return m_directory;
    }

    /*************************************************************************/
    inline std::string directory_string(void) const {
        return m_directory.string();
    }

    /*************************************************************************/
    inline std::string path(const std::string& a_FILE_NAME) const {
        return (m_directory / a_FILE_NAME).string();
    }
};

}  // namespace printemps::test_utility

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
