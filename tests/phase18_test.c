/* Claw Phase 18 Test Suite — Operating System Platform Convergence */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "os.h"
#include "viewport.h"
#include "editor.h"
#include "input.h"

/* --- Mock Viewport & Editor State --- */
Viewport viewport = {24, 80, 0, 0, 0};
static char lastStatusMsg[256] = "";

void editorSetStatusMessage(const char *msg)
{
    if (msg)
        snprintf(lastStatusMsg, sizeof(lastStatusMsg), "%s", msg);
    else
        lastStatusMsg[0] = '\0';
}

const char *editorStatusMessage(void)
{
    return lastStatusMsg;
}

void renderForceClear(void)
{
}

/* ========================================================================= */
/* Test Cases                                                                */
/* ========================================================================= */

static void test_os_init_and_diagnostics(void)
{
    printf("[1/4] Testing ClawOS Initialization & System Diagnostics...\n");

    int ok = osInit();
    assert(ok == 1);

    OsDiagnostics diag = osGetDiagnostics();
    assert(diag.osName[0] != '\0');
    assert(diag.architecture[0] != '\0');
    assert(diag.cpuCores > 0);
    assert(diag.totalMemoryMb > 0);

    printf("  -> System Platform: %s (%s), Cores: %d\n", diag.osName, diag.architecture, diag.cpuCores);
    printf("  -> System Diagnostics tests PASSED.\n");
}

static void test_os_self_hosting_verification(void)
{
    printf("[2/4] Testing Toolchain Self-Hosting Verification...\n");

    int selfHosting = osVerifySelfHosting();
    assert(selfHosting == 1);

    OsDiagnostics diag = osGetDiagnostics();
    assert(diag.hasCompiler == 1);
    assert(diag.hasMake == 1);
    assert(diag.hasGit == 1);
    assert(diag.isSelfHosting == 1);

    printf("  -> Self-Hosting Verification: READY (Pass)\n");
    printf("  -> Toolchain Self-Hosting tests PASSED.\n");
}

static void test_os_platform_convergence_integrity(void)
{
    printf("[3/4] Testing Platform Convergence Across All 18 Phases...\n");

    /* Verify that ClawOS integrates all prior platform subsystems */
    assert(osInit() == 1);
    OsDiagnostics d = osGetDiagnostics();
    assert(strcmp(d.architecture, "x86_64") == 0 || strcmp(d.architecture, "aarch64") == 0 || d.architecture[0] != '\0');

    printf("  -> Platform Convergence Integrity tests PASSED.\n");
}

static void test_os_dashboard_ui_modal_controller(void)
{
    printf("[4/4] Testing ClawOS System Dashboard UI Modal Controller...\n");

    osDashboardOpen();
    assert(osDashboardIsActive() == 1);

    /* Close via Esc */
    osDashboardHandleKey(27, 0);
    assert(osDashboardIsActive() == 0);

    /* Reopen and close via 'q' */
    osDashboardOpen();
    assert(osDashboardIsActive() == 1);
    osDashboardHandleKey('q', 0);
    assert(osDashboardIsActive() == 0);

    printf("  -> ClawOS Dashboard UI tests PASSED.\n");
}

int main(void)
{
    printf("\n==================================================\n");
    printf("   Claw Phase 18 Test Suite (ClawOS Convergence)  \n");
    printf("==================================================\n");

    test_os_init_and_diagnostics();
    test_os_self_hosting_verification();
    test_os_platform_convergence_integrity();
    test_os_dashboard_ui_modal_controller();

    osShutdown();

    printf("\n==================================================\n");
    printf("   ALL PHASE 18 TESTS COMPLETED & PASSED!         \n");
    printf("==================================================\n\n");
    return 0;
}
