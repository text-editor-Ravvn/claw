/* Claw Phase 17 Test Suite — Turbo Boost Performance Engine */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "boost.h"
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

static void test_boost_init_and_toggle(void)
{
    printf("[1/6] Testing Turbo Boost Initialization & Mode Toggling...\n");

    int ok = boostInit();
    assert(ok == 1);
    assert(boostIsEnabled() == 1);

    int newState = boostToggle();
    assert(newState == 0);
    assert(boostIsEnabled() == 0);

    newState = boostToggle();
    assert(newState == 1);
    assert(boostIsEnabled() == 1);

    printf("  -> Turbo Boost Initialization tests PASSED.\n");
}

static void test_boost_dirty_row_bitmask(void)
{
    printf("[2/6] Testing Dirty-Row Bitmask Cache Operations...\n");

    boostClearDirty();
    assert(boostIsRowDirty(5) == 0);
    assert(boostIsRowDirty(12) == 0);

    boostMarkRowDirty(5);
    assert(boostIsRowDirty(5) == 1);
    assert(boostIsRowDirty(6) == 0);

    boostMarkRowDirty(12);
    assert(boostIsRowDirty(12) == 1);

    boostMarkAllDirty();
    assert(boostIsRowDirty(0) == 1);
    assert(boostIsRowDirty(23) == 1);
    assert(boostIsRowDirty(79) == 1);

    printf("  -> Dirty-Row Bitmask Cache tests PASSED.\n");
}

static void test_boost_ansi_compression(void)
{
    printf("[3/6] Testing Redundant ANSI Sequence Compression...\n");

    const char *redundant = "\033[32mHello \033[32mWorld\033[0m";
    char compressed[128];
    size_t outLen = boostCompressAnsi(redundant, compressed, sizeof(compressed));
    assert(outLen > 0);

    /* Second identical \033[32m should be omitted */
    assert(strcmp(compressed, "\033[32mHello World\033[0m") == 0);

    /* Test repeated reset compression */
    const char *doubleReset = "Text\033[0m\033[0mEnd";
    char resetComp[64];
    boostCompressAnsi(doubleReset, resetComp, sizeof(resetComp));
    assert(strcmp(resetComp, "Text\033[0mEnd") == 0);

    printf("  -> Original:   '%s' (%lu bytes)\n", redundant, (unsigned long)strlen(redundant));
    printf("  -> Compressed: '%s' (%lu bytes)\n", compressed, (unsigned long)strlen(compressed));
    printf("  -> ANSI Compression tests PASSED.\n");
}

static void test_boost_scratch_arena(void)
{
    printf("[4/6] Testing Fast Scratch Memory Arena Allocation...\n");

    boostArenaReset();
    void *p1 = boostArenaAlloc(128);
    assert(p1 != NULL);

    void *p2 = boostArenaAlloc(256);
    assert(p2 != NULL);
    assert(p2 > p1);

    BoostStats s = boostGetStats();
    assert(s.arenaUsed >= 384);

    boostArenaReset();
    s = boostGetStats();
    assert(s.arenaUsed == 0);

    printf("  -> Scratch Memory Arena tests PASSED.\n");
}

static void test_boost_render_telemetry(void)
{
    printf("[5/6] Testing Boost Telemetry & FPS Calculation...\n");

    boostRecordRender(120, 24, 18, 500, 350);
    BoostStats s = boostGetStats();
    assert(s.framesRendered >= 1);
    assert(s.dirtyRowsSkipped >= 18);
    assert(s.bytesCompressed >= 150);
    assert(s.averageFps >= 30);

    printf("  -> Telemetry: FPS=%d, Latency=%lld us, SkippedRows=%lld\n",
           s.averageFps, s.lastFrameDurationUs, s.dirtyRowsSkipped);
    printf("  -> Telemetry & FPS tests PASSED.\n");
}

static void test_boost_hud_modal_controller(void)
{
    printf("[6/6] Testing Turbo Boost HUD Modal Controller...\n");

    boostDashboardOpen();
    assert(boostDashboardIsActive() == 1);

    /* Toggle boost via 't' */
    int before = boostIsEnabled();
    boostDashboardHandleKey('t', 0);
    assert(boostIsEnabled() == !before);
    boostDashboardHandleKey('t', 0);
    assert(boostIsEnabled() == before);

    /* Reset metrics via 'r' */
    boostDashboardHandleKey('r', 0);

    /* Close via Esc */
    boostDashboardHandleKey(27, 0);
    assert(boostDashboardIsActive() == 0);

    printf("  -> Turbo Boost HUD Modal tests PASSED.\n");
}

int main(void)
{
    printf("\n==================================================\n");
    printf("     Claw Phase 17 Test Suite (Turbo Boost)       \n");
    printf("==================================================\n");

    test_boost_init_and_toggle();
    test_boost_dirty_row_bitmask();
    test_boost_ansi_compression();
    test_boost_scratch_arena();
    test_boost_render_telemetry();
    test_boost_hud_modal_controller();

    boostShutdown();

    printf("\n==================================================\n");
    printf("     ALL PHASE 17 TESTS COMPLETED & PASSED!       \n");
    printf("==================================================\n\n");
    return 0;
}
