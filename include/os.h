/* Claw Operating System Convergence & System Diagnostics Header (Phase 18) */
#ifndef OS_H
#define OS_H

#include <stddef.h>

typedef struct
{
    char osName[64];
    char kernelRelease[64];
    char architecture[32];
    int cpuCores;
    long long totalMemoryMb;
    long long freeMemoryMb;
    int hasCompiler;      /* 1 if gcc/clang detected */
    int hasMake;          /* 1 if make detected */
    int hasGit;           /* 1 if git detected */
    int isSelfHosting;    /* 1 if complete dev toolchain present */
    char hostname[64];
    long uptimeSeconds;
} OsDiagnostics;

typedef struct
{
    int active;
    char statusMessage[128];
} OsDashboardState;

extern OsDashboardState osUI;

/* --- ClawOS Convergence Engine --- */
int osInit(void);
void osShutdown(void);
OsDiagnostics osGetDiagnostics(void);
int osVerifySelfHosting(void);

/* --- ClawOS UI Modal --- */
void osDashboardOpen(void);
void osDashboardClose(void);
int osDashboardIsActive(void);
void osDashboardHandleKey(int key, int modifiers);
void osDashboardDraw(void);

#endif /* OS_H */
