/* Claw Operating System Diagnostics Dashboard View (Phase 18) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "os.h"
#include "viewport.h"
#include "editor.h"
#include "input.h"
#include "render.h"

static OsDiagnostics cachedOsDiag;
static int osDiagCached = 0;

void osDashboardOpen(void)
{
    osUI.active = 1;
    cachedOsDiag = osGetDiagnostics();
    osDiagCached = 1;
    snprintf(osUI.statusMessage, sizeof(osUI.statusMessage), "ClawOS System Diagnostics. Esc / q: Exit");
}

void osDashboardClose(void)
{
    osUI.active = 0;
    renderForceClear();
}

int osDashboardIsActive(void)
{
    return osUI.active;
}

void osDashboardHandleKey(int key, int modifiers)
{
    (void)modifiers;
    if (!osUI.active)
        return;

    if (key == 27 || key == 'q') /* ESC or q */
    {
        osDashboardClose();
        return;
    }
}

void osDashboardDraw(void)
{
    if (!osUI.active)
        return;

    printf("\033[H\033[2J");
    printf("\033[1;37;46m === CLAW OPERATING SYSTEM PLATFORM CONVERGENCE (Phase 18) === \033[0m\r\n");

    if (!osDiagCached)
    {
        cachedOsDiag = osGetDiagnostics();
        osDiagCached = 1;
    }
    OsDiagnostics d = cachedOsDiag;

    printf("OS Platform:  \033[1m%s\033[0m (%s)\r\n", d.osName, d.architecture);
    printf("Kernel:       \033[36m%s\033[0m\r\n", d.kernelRelease);
    printf("Host:         %s | CPU Cores: %d\r\n", d.hostname, d.cpuCores);
    printf("RAM Memory:   %lld MB Total / %lld MB Free\r\n", d.totalMemoryMb, d.freeMemoryMb);
    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");

    printf("\033[1;33mToolchain Self-Hosting Verification:\033[0m\r\n");
    printf("  [%s] C Compiler (gcc/clang)\r\n", d.hasCompiler ? "\033[32mPASS\033[0m" : "\033[31mFAIL\033[0m");
    printf("  [%s] Build Automation (make)\r\n", d.hasMake ? "\033[32mPASS\033[0m" : "\033[31mFAIL\033[0m");
    printf("  [%s] Version Control (git)\r\n", d.hasGit ? "\033[32mPASS\033[0m" : "\033[31mFAIL\033[0m");
    printf("  [%s] Self-Hosting Developer Environment Ready\r\n", d.isSelfHosting ? "\033[32mPASS\033[0m" : "\033[31mFAIL\033[0m");

    printf("\r\n\033[1;32mClaw Architecture Evolution Status: All 18 Phases Complete!\033[0m\r\n");
    printf("  ✓ Phases 1-9:   Core Editor, History, Customization, IDE Foundation & Git\r\n");
    printf("  ✓ Phases 10-13: Language Ecosystem, LSP, DAP & Extension Marketplace\r\n");
    printf("  ✓ Phases 14-18: Swarm AI, Teamwork, Planning/Goals, Turbo Boost & ClawOS\r\n");

    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");
    printf("\033[1mControls:\033[0m Esc / q: Exit Dashboard\r\n");
    printf("\033[33mStatus: %s\033[0m\r\n", osUI.statusMessage);
}
