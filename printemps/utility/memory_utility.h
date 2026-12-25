/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_MEMORY_UTILITY_H__
#define PRINTEMPS_UTILITY_MEMORY_UTILITY_H__

#if defined(__APPLE__) && defined(__MACH__)
#if defined(__GNUC__) && !defined(__clang__) && !defined(_Static_assert)
#define _Static_assert static_assert
#define PRINTEMPS_UNDEF_STATIC_ASSERT__
#endif
#include <mach/mach.h>
#ifdef PRINTEMPS_UNDEF_STATIC_ASSERT__
#undef _Static_assert
#undef PRINTEMPS_UNDEF_STATIC_ASSERT__
#endif
#include <sys/resource.h>
#elif defined(__linux__) || defined(__linux) || defined(linux)
#include <sys/resource.h>
#include <unistd.h>
#include <cstdio>
#elif defined(_WIN32) || defined(_WIN64)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#elif defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__) || \
    defined(__DragonFly__) || defined(__bsdi__)
#include <sys/resource.h>
#include <sys/types.h>
#include <unistd.h>
#elif defined(__unix__) || defined(__unix) || defined(unix)
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace printemps::utility {
#if defined(_WIN32) || defined(_WIN64)
/******************************************************************************/
inline bool get_windows_process_memory_counters(
    PROCESS_MEMORY_COUNTERS* a_counters_ptr) {
    typedef BOOL(WINAPI * GetProcessMemoryInfoFunction)(
        HANDLE, PPROCESS_MEMORY_COUNTERS, DWORD);
    static GetProcessMemoryInfoFunction get_process_memory_info = nullptr;
    static bool                         is_initialized          = false;
    if (!is_initialized) {
        HMODULE psapi_module = LoadLibraryA("psapi.dll");
        if (psapi_module != nullptr) {
            get_process_memory_info =
                reinterpret_cast<GetProcessMemoryInfoFunction>(
                    reinterpret_cast<void (*)(void)>(
                        GetProcAddress(psapi_module, "GetProcessMemoryInfo")));
        }
        if (get_process_memory_info == nullptr) {
            HMODULE kernel32_module = GetModuleHandleA("kernel32.dll");
            if (kernel32_module != nullptr) {
                get_process_memory_info =
                    reinterpret_cast<GetProcessMemoryInfoFunction>(
                        reinterpret_cast<void (*)(void)>(GetProcAddress(
                            kernel32_module, "K32GetProcessMemoryInfo")));
            }
        }
        is_initialized = true;
    }
    return get_process_memory_info != nullptr &&
           get_process_memory_info(GetCurrentProcess(), a_counters_ptr,
                                   sizeof(*a_counters_ptr)) != 0;
}
#endif

/******************************************************************************/
inline std::size_t get_current_rss_bytes(void) {
#if defined(__APPLE__) && defined(__MACH__)
    mach_task_basic_info   info;
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO,
                  reinterpret_cast<task_info_t>(&info),
                  &count) == KERN_SUCCESS) {
        return static_cast<std::size_t>(info.resident_size);
    }
    return 0;
#elif defined(__linux__) || defined(__linux) || defined(linux)
    long  rss_pages = 0;
    FILE* fp        = std::fopen("/proc/self/statm", "r");
    if (fp != nullptr) {
        long dummy = 0;
        if (std::fscanf(fp, "%ld %ld", &dummy, &rss_pages) == 2) {
            std::fclose(fp);
            long page_size = sysconf(_SC_PAGESIZE);
            if (page_size > 0 && rss_pages >= 0) {
                return static_cast<std::size_t>(rss_pages) *
                       static_cast<std::size_t>(page_size);
            }
        } else {
            std::fclose(fp);
        }
    }
    // Fallback to getrusage if /proc/self/statm is unavailable
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<std::size_t>(usage.ru_maxrss) * 1024;
    }
    return 0;
#elif defined(_WIN32) || defined(_WIN64)
    PROCESS_MEMORY_COUNTERS counters;
    if (get_windows_process_memory_counters(&counters)) {
        return static_cast<std::size_t>(counters.WorkingSetSize);
    }
    return 0;
#elif defined(RUSAGE_SELF)
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<std::size_t>(usage.ru_maxrss) * 1024;
    }
    return 0;
#else
    return 0;
#endif
}

/******************************************************************************/
inline std::size_t get_peak_rss_bytes(void) {
#if defined(__APPLE__) && defined(__MACH__)
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        // macOS: ru_maxrss is in bytes
        return static_cast<std::size_t>(usage.ru_maxrss);
    }
    return 0;
#elif defined(__linux__) || defined(__linux) || defined(linux)
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        // Linux: ru_maxrss is in kilobytes
        return static_cast<std::size_t>(usage.ru_maxrss) * 1024;
    }
    return 0;
#elif defined(_WIN32) || defined(_WIN64)
    PROCESS_MEMORY_COUNTERS counters;
    if (get_windows_process_memory_counters(&counters)) {
        return static_cast<std::size_t>(counters.PeakWorkingSetSize);
    }
    return 0;
#elif defined(RUSAGE_SELF)
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<std::size_t>(usage.ru_maxrss) * 1024;
    }
    return 0;
#else
    return 0;
#endif
}

/******************************************************************************/
inline double get_current_rss_mb(void) {
    constexpr double BYTES_PER_MB = 1024.0 * 1024.0;
    return static_cast<double>(get_current_rss_bytes()) / BYTES_PER_MB;
}

/******************************************************************************/
inline double get_peak_rss_mb(void) {
    constexpr double BYTES_PER_MB = 1024.0 * 1024.0;
    return static_cast<double>(get_peak_rss_bytes()) / BYTES_PER_MB;
}

}  // namespace printemps::utility

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
