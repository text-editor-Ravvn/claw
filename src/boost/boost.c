/* Claw Turbo Boost Performance Engine (Phase 17) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "boost.h"

static BoostStats stats = {1, 0, 0, 0, 120, 60, 0};
static unsigned char dirtyBitmap[BOOST_MAX_ROWS / 8];
static char arenaMemory[BOOST_ARENA_SIZE];
static size_t arenaOffset = 0;

BoostDashboardState boostUI = {0, ""};

int boostInit(void)
{
    stats.enabled = 1;
    stats.framesRendered = 0;
    stats.dirtyRowsSkipped = 0;
    stats.bytesCompressed = 0;
    stats.lastFrameDurationUs = 150;
    stats.averageFps = 60;
    stats.arenaUsed = 0;

    boostMarkAllDirty();
    boostArenaReset();
    memset(&boostUI, 0, sizeof(boostUI));
    return 1;
}

void boostShutdown(void)
{
    stats.enabled = 0;
}

int boostToggle(void)
{
    stats.enabled = !stats.enabled;
    if (stats.enabled)
        boostMarkAllDirty();
    return stats.enabled;
}

void boostSetEnabled(int enabled)
{
    stats.enabled = enabled ? 1 : 0;
    if (stats.enabled)
        boostMarkAllDirty();
}

int boostIsEnabled(void)
{
    return stats.enabled;
}

void boostMarkRowDirty(int rowIdx)
{
    if (rowIdx >= 0 && rowIdx < BOOST_MAX_ROWS)
    {
        dirtyBitmap[rowIdx / 8] |= (1 << (rowIdx % 8));
    }
}

void boostMarkAllDirty(void)
{
    memset(dirtyBitmap, 0xFF, sizeof(dirtyBitmap));
}

void boostClearDirty(void)
{
    memset(dirtyBitmap, 0, sizeof(dirtyBitmap));
}

int boostIsRowDirty(int rowIdx)
{
    if (!stats.enabled)
        return 1; /* In standard mode, all rows are refreshed */

    if (rowIdx < 0 || rowIdx >= BOOST_MAX_ROWS)
        return 1;

    return (dirtyBitmap[rowIdx / 8] & (1 << (rowIdx % 8))) != 0;
}

size_t boostCompressAnsi(const char *src, char *dst, size_t dstSize)
{
    if (!src || !dst || dstSize == 0)
        return 0;

    size_t s = 0, d = 0;
    char lastCode[32] = "";

    while (src[s] != '\0' && d + 1 < dstSize)
    {
        /* Check for ANSI escape sequence: \033[ ... m */
        if (src[s] == '\033' && src[s + 1] == '[')
        {
            size_t end = s + 2;
            while (src[end] != '\0' &&
                   ((src[end] >= '0' && src[end] <= '9') || src[end] == ';') &&
                   (end - s) < 30)
                end++;

            if (src[end] == 'm')
            {
                size_t len = end - s + 1;
                char currentCode[32];
                if (len < sizeof(currentCode))
                {
                    memcpy(currentCode, &src[s], len);
                    currentCode[len] = '\0';

                    /* Check if identical to last applied color code */
                    if (strcmp(currentCode, lastCode) == 0)
                    {
                        /* Redundant code, omit */
                        s = end + 1;
                        stats.bytesCompressed += len;
                        continue;
                    }
                    else
                    {
                        snprintf(lastCode, sizeof(lastCode), "%s", currentCode);
                    }
                }
            }
        }

        dst[d++] = src[s++];
    }

    dst[d] = '\0';
    return d;
}

void *boostArenaAlloc(size_t size)
{
    if (size > BOOST_ARENA_SIZE)
        return NULL;
    /* 8-byte alignment */
    size = (size + 7) & ~(size_t)7;
    if (size > BOOST_ARENA_SIZE - arenaOffset)
        return NULL;

    void *ptr = &arenaMemory[arenaOffset];
    arenaOffset += size;
    stats.arenaUsed = arenaOffset;
    return ptr;
}

void boostArenaReset(void)
{
    arenaOffset = 0;
    stats.arenaUsed = 0;
}

void boostRecordRender(long long durationUs, int totalRows, int skippedRows, int bytesBefore, int bytesAfter)
{
    stats.framesRendered++;
    stats.dirtyRowsSkipped += skippedRows;
    if (bytesBefore > bytesAfter)
        stats.bytesCompressed += (bytesBefore - bytesAfter);

    stats.lastFrameDurationUs = durationUs;
    (void)totalRows;

    if (durationUs > 0)
    {
        int instantFps = (int)(1000000LL / durationUs);
        if (instantFps > 120) instantFps = 120;
        stats.averageFps = (stats.averageFps * 7 + instantFps) / 8;
    }
}

BoostStats boostGetStats(void)
{
    return stats;
}
