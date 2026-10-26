/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_MEMORY_UTILITY_H__
#define PRINTEMPS_UTILITY_MEMORY_UTILITY_H__

#if defined(__APPLE__) && defined(__MACH__)
#include <mach/mach.h>
#include <sys/resource.h>
#elif defined(__linux__) || defined(__linux) || defined(linux)
#include <sys/resource.h>
#include <unistd.h>
#include <cstdio>
#elif defined(_WIN32) || defined(_WIN64)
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
    FILE *fp        = std::fopen("/proc/self/statm", "r");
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
    PROCESS_MEMORY_COUNTERS pmc;
    typedef BOOL(WINAPI * PFN_GetProcessMemoryInfo)(
        HANDLE, PPROCESS_MEMORY_COUNTERS, DWORD);
    static PFN_GetProcessMemoryInfo pfnGetProcessMemoryInfo = nullptr;
    static bool                     initialized             = false;
    if (!initialized) {
        HMODULE hPsapi = LoadLibraryA("psapi.dll");
        if (hPsapi != nullptr) {
            pfnGetProcessMemoryInfo =
                reinterpret_cast<PFN_GetProcessMemoryInfo>(
                    GetProcAddress(hPsapi, "GetProcessMemoryInfo"));
        }
        if (pfnGetProcessMemoryInfo == nullptr) {
            HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
            if (hKernel32 != nullptr) {
                pfnGetProcessMemoryInfo =
                    reinterpret_cast<PFN_GetProcessMemoryInfo>(
                        GetProcAddress(hKernel32, "K32GetProcessMemoryInfo"));
            }
        }
        initialized = true;
    }
    if (pfnGetProcessMemoryInfo != nullptr &&
        pfnGetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return static_cast<std::size_t>(pmc.WorkingSetSize);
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
    PROCESS_MEMORY_COUNTERS pmc;
    typedef BOOL(WINAPI * PFN_GetProcessMemoryInfo)(
        HANDLE, PPROCESS_MEMORY_COUNTERS, DWORD);
    static PFN_GetProcessMemoryInfo pfnGetProcessMemoryInfo = nullptr;
    static bool                     initialized             = false;
    if (!initialized) {
        HMODULE hPsapi = LoadLibraryA("psapi.dll");
        if (hPsapi != nullptr) {
            pfnGetProcessMemoryInfo =
                reinterpret_cast<PFN_GetProcessMemoryInfo>(
                    GetProcAddress(hPsapi, "GetProcessMemoryInfo"));
        }
        if (pfnGetProcessMemoryInfo == nullptr) {
            HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
            if (hKernel32 != nullptr) {
                pfnGetProcessMemoryInfo =
                    reinterpret_cast<PFN_GetProcessMemoryInfo>(
                        GetProcAddress(hKernel32, "K32GetProcessMemoryInfo"));
            }
        }
        initialized = true;
    }
    if (pfnGetProcessMemoryInfo != nullptr &&
        pfnGetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return static_cast<std::size_t>(pmc.PeakWorkingSetSize);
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
