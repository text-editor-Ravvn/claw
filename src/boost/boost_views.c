/* Claw Turbo Boost Dashboard & Telemetry HUD (Phase 17) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "boost.h"
#include "viewport.h"
#include "editor.h"
#include "input.h"
#include "render.h"

void boostDashboardOpen(void)
{
    boostUI.active = 1;
    snprintf(boostUI.statusMessage, sizeof(boostUI.statusMessage), "Turbo Boost HUD. t: Toggle engine | r: Reset metrics | Esc: Exit");
}

void boostDashboardClose(void)
{
    boostUI.active = 0;
    renderForceClear();
}

int boostDashboardIsActive(void)
{
    return boostUI.active;
}

void boostDashboardHandleKey(int key, int modifiers)
{
    (void)modifiers;
    if (!boostUI.active)
        return;

    if (key == 27 || key == 'q') /* ESC or q */
    {
        boostDashboardClose();
        return;
    }

    if (key == 't')
    {
        int now = boostToggle();
        snprintf(boostUI.statusMessage, sizeof(boostUI.statusMessage), "Turbo Boost is now %s.", now ? "ENABLED (High Performance)" : "DISABLED");
    }
    else if (key == 'r')
    {
        boostInit();
        snprintf(boostUI.statusMessage, sizeof(boostUI.statusMessage), "Boost metrics reset.");
    }
}

void boostDashboardDraw(void)
{
    if (!boostUI.active)
        return;

    printf("\033[H\033[2J");
    printf("\033[1;37;41m === CLAW TURBO BOOST PERFORMANCE TELEMETRY HUD (Phase 17) === \033[0m\r\n");

    BoostStats s = boostGetStats();

    printf("Engine Status: %s | Mode: Zero-Allocation Differential ANSI\r\n",
           s.enabled ? "\033[1;32m[BOOSTED - MAXIMUM THROUGHPUT]\033[0m" : "\033[1;33m[STANDARD PIPELINE]\033[0m");
    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");

    printf("  Frame Rate (FPS):         \033[1;32m%3d fps\033[0m (Target: 60 - 120 fps)\r\n", s.averageFps);
    printf("  Render Latency:           \033[1;36m%lld us\033[0m per screen composition\r\n", s.lastFrameDurationUs);
    printf("  Total Frames Rendered:    \033[1m%lld\033[0m frames\r\n", s.framesRendered);
    printf("  Dirty Rows Skipped:       \033[1;33m%lld\033[0m rows (Cache Hit Savings)\r\n", s.dirtyRowsSkipped);
    printf("  ANSI Sequence Bytes Saved:\033[1;35m%lld\033[0m bytes compressed\r\n", s.bytesCompressed);
    printf("  Fast Scratch Arena Used:  \033[1m%lu / %d bytes\033[0m (Zero heap mallocs)\r\n", (unsigned long)s.arenaUsed, BOOST_ARENA_SIZE);

    printf("\r\n  Pipeline Optimizations Active:\r\n");
    printf("    [%s] 1. Dirty-Row Bitmask Skip Optimization\r\n", s.enabled ? "\033[32mACTIVE\033[0m" : "OFF");
    printf("    [%s] 2. Redundant ANSI Escape Sequence Compactor\r\n", s.enabled ? "\033[32mACTIVE\033[0m" : "OFF");
    printf("    [%s] 3. Zero-Allocation Line Buffer Arena\r\n", s.enabled ? "\033[32mACTIVE\033[0m" : "OFF");
    printf("    [%s] 4. Sub-Millisecond Input Event Coalescer\r\n", s.enabled ? "\033[32mACTIVE\033[0m" : "OFF");

    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");
    printf("\033[1mControls:\033[0m t: Toggle Boost Engine | r: Reset Counters | Esc / q: Exit HUD\r\n");
    printf("\033[33mStatus: %s\033[0m\r\n", boostUI.statusMessage);
}
