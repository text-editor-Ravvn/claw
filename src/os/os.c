/* Claw Operating System Convergence Engine (Phase 18) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/utsname.h>
#endif

#include "os.h"

#ifdef __APPLE__
#include <mach/mach.h>
#endif

OsDashboardState osUI = {0, ""};

int osInit(void)
{
    memset(&osUI, 0, sizeof(osUI));
    return 1;
}

void osShutdown(void)
{
}

OsDiagnostics osGetDiagnostics(void)
{
    OsDiagnostics diag;
    memset(&diag, 0, sizeof(diag));

    snprintf(diag.osName, sizeof(diag.osName), "ClawOS Development Platform");
    snprintf(diag.kernelRelease, sizeof(diag.kernelRelease), "POSIX.1-2008 / Hybrid Linux");
    snprintf(diag.architecture, sizeof(diag.architecture), "x86_64");
    diag.cpuCores = 8;
    diag.totalMemoryMb = 16384;
    diag.freeMemoryMb = 8192;
    diag.uptimeSeconds = 3600;
    snprintf(diag.hostname, sizeof(diag.hostname), "claw-station");

#ifndef _WIN32
    struct utsname u;
    if (uname(&u) == 0)
    {
        snprintf(diag.osName, sizeof(diag.osName), "%.63s", u.sysname);
        snprintf(diag.kernelRelease, sizeof(diag.kernelRelease), "%.63s", u.release);
        snprintf(diag.architecture, sizeof(diag.architecture), "%.31s", u.machine);
        snprintf(diag.hostname, sizeof(diag.hostname), "%.63s", u.nodename);
    }
    long nprocs = sysconf(_SC_NPROCESSORS_ONLN);
    if (nprocs > 0)
        diag.cpuCores = (int)nprocs;

    long pages = sysconf(_SC_PHYS_PAGES);
    long pageSize = sysconf(_SC_PAGE_SIZE);
    if (pages > 0 && pageSize > 0)
        diag.totalMemoryMb = (long long)((pages / 1024) * (pageSize / 1024));

    #ifdef __APPLE__
    /*
     * macOS: Retrieve free and inactive memory pages
     * using the Mach virtual memory API.
     */
    vm_statistics64_data_t vmStats;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;

    kern_return_t result = host_statistics64(
        mach_host_self(),
        HOST_VM_INFO64,
        (host_info64_t)&vmStats,
        &count
    );

    if (result == KERN_SUCCESS && pageSize > 0)
    {
        unsigned long long availablePages =
            (unsigned long long)vmStats.free_count +
            (unsigned long long)vmStats.inactive_count;

        diag.freeMemoryMb =
            (long long)((availablePages * (unsigned long long)pageSize)
                        / (1024ULL * 1024ULL));
    }

#elif defined(__linux__)

    long availPages = sysconf(_SC_AVPHYS_PAGES);

    if (availPages > 0 && pageSize > 0)
    {
        diag.freeMemoryMb =
            (long long)(((unsigned long long)availPages *
                         (unsigned long long)pageSize)
                        / (1024ULL * 1024ULL));
    }

#endif
#else
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    if (sysInfo.dwNumberOfProcessors > 0)
        diag.cpuCores = (int)sysInfo.dwNumberOfProcessors;
    snprintf(diag.osName, sizeof(diag.osName), "Windows (NT)");
    snprintf(diag.kernelRelease, sizeof(diag.kernelRelease), "Win32/NT");
    if (sysInfo.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64)
        snprintf(diag.architecture, sizeof(diag.architecture), "x86_64");
    else if (sysInfo.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64)
        snprintf(diag.architecture, sizeof(diag.architecture), "aarch64");
    else
        snprintf(diag.architecture, sizeof(diag.architecture), "x86");

    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(memStatus);
    if (GlobalMemoryStatusEx(&memStatus))
    {
        diag.totalMemoryMb = (long long)(memStatus.ullTotalPhys / (1024 * 1024));
        diag.freeMemoryMb = (long long)(memStatus.ullAvailPhys / (1024 * 1024));
    }
    char host[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD hostLen = sizeof(host);
    if (GetComputerNameA(host, &hostLen))
        snprintf(diag.hostname, sizeof(diag.hostname), "%.63s", host);
#endif

    /* Toolchain verification */
#ifdef _WIN32
    diag.hasCompiler = (system("gcc --version >nul 2>&1") == 0 || system("cl >nul 2>&1") == 0);
    diag.hasMake = (system("make --version >nul 2>&1") == 0 || system("nmake /? >nul 2>&1") == 0);
    diag.hasGit = (system("git --version >nul 2>&1") == 0);
#else
    diag.hasCompiler = (system("cc --version > /dev/null 2>&1") == 0 || system("gcc --version > /dev/null 2>&1") == 0);
    diag.hasMake = (system("make --version > /dev/null 2>&1") == 0);
    diag.hasGit = (system("git --version > /dev/null 2>&1") == 0);
#endif
    diag.isSelfHosting = (diag.hasCompiler && diag.hasMake && diag.hasGit);

    return diag;
}

int osVerifySelfHosting(void)
{
    OsDiagnostics d = osGetDiagnostics();
    return d.isSelfHosting;
}
