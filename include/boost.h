/* Claw Turbo Boost Performance Engine Header (Phase 17) */
#ifndef BOOST_H
#define BOOST_H

#include <stddef.h>

#define BOOST_ARENA_SIZE 65536
#define BOOST_MAX_ROWS 256

typedef struct
{
    int enabled;
    long long framesRendered;
    long long dirtyRowsSkipped;
    long long bytesCompressed;
    long long lastFrameDurationUs;
    int averageFps;
    size_t arenaUsed;
} BoostStats;

typedef struct
{
    int active;
    char statusMessage[128];
} BoostDashboardState;

extern BoostDashboardState boostUI;

/* --- Turbo Boost Core Engine --- */
int boostInit(void);
void boostShutdown(void);
int boostToggle(void);
void boostSetEnabled(int enabled);
int boostIsEnabled(void);

/* Dirty-Row Bitmap Cache */
void boostMarkRowDirty(int rowIdx);
void boostMarkAllDirty(void);
void boostClearDirty(void);
int boostIsRowDirty(int rowIdx);

/* ANSI Compression & Compositing */
size_t boostCompressAnsi(const char *src, char *dst, size_t dstSize);

/* Fast Scratch Memory Arena */
void *boostArenaAlloc(size_t size);
void boostArenaReset(void);

/* Telemetry & Metrics */
void boostRecordRender(long long durationUs, int totalRows, int skippedRows, int bytesBefore, int bytesAfter);
BoostStats boostGetStats(void);

/* --- Boost UI HUD / Modal --- */
void boostDashboardOpen(void);
void boostDashboardClose(void);
int boostDashboardIsActive(void);
void boostDashboardHandleKey(int key, int modifiers);
void boostDashboardDraw(void);

#endif /* BOOST_H */
