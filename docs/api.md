# Claw Public C API Reference Manual (Phases 1–18)

## 1. Core Text Buffer, Cursor & Clipboard API (`include/buffer.h`, `include/cursor.h`)
```c
/* Row operations */
void rowInsertChar(Row *row, int at, int c);
void rowAppendString(Row *row, char *s, size_t len);
void rowDeleteChar(Row *row, int at);
void rowFree(Row *row);

/* Buffer operations */
void bufferInit(void);
void bufferFree(void);
void bufferInsertRow(int at, char *s, size_t len);
void bufferDeleteRow(int at);
void bufferUpdateRow(Row *row);

/* Cursor state & navigation */
typedef struct {
    int x;
    int y;
    int desiredX;
} Cursor;

void moveCursorLeft(void);
void moveCursorRight(void);
void moveCursorUp(void);
void moveCursorDown(void);
void moveCursorWordLeft(void);
void moveCursorWordRight(void);
void jumpToBracketMatch(void);
void moveCursorToStart(void);
void moveCursorToEnd(void);
void moveCursorPageUp(int pageSize);
void moveCursorPageDown(int pageSize);
void moveCursorToFileStart(void);
void moveCursorToFileEnd(void);

/* Interactive Selection */
void selectionClear(void);
void selectionStart(void);
void selectionUpdate(void);
int selectionIsActive(void);
int selectionContains(int row, int col);
void selectionDelete(void);

/* Internal Clipboard */
void clipboardCopy(void);
void clipboardCut(void);
void clipboardPaste(void);
const char *clipboardGetText(void);
void clipboardClear(void);
```

---

## 2. Transactional History API (`include/history.h`)
```c
#define HISTORY_MAX 1000

#define ACTION_INSERT  1
#define ACTION_DELETE  2
#define ACTION_NEWLINE 3
#define ACTION_JOIN    4

void historyInit(void);
void historyInitAll(void);
void historySelectBuffer(int bufferId);
void historyRemoveBuffer(int bufferId);

void historyPushInsert(int row, int col, char ch);
void historyPushDelete(int row, int col, char ch);
void historyPushNewLine(int row, int col);
void historyPushJoin(int row, int col);

int historyUndo(void);
void historyRedo(void);

void historySetRecording(int enabled);
int historyIsRecording(void);
```

---

## 3. Terminal Raw Mode, Viewport, Layout & Search (`include/rawmode.h`, `include/viewport.h`, `include/layout.h`, `include/search.h`)
```c
/* Raw Mode & Resize (include/rawmode.h) */
void enableRawMode(void);
void disableRawMode(void);
int rawModeResizePending(void);

/* Viewport & Visual Column Conversion (include/viewport.h) */
void viewportInit(void);
void scrollEditor(void);
void viewportUpdateSize(void);
int viewportVisualCol(const Row *row, int byteCol);

/* Layout Visibility (include/layout.h) */
void layoutInit(void);
int layoutIsStatusBarVisible(void);
void layoutToggleLineNumbers(void);
void layoutToggleStatusBar(void);
void layoutToggleWelcome(void);
void layoutToggleCenteredMode(void);
void layoutToggleWideMode(void);

/* Search & Replace (include/search.h) */
#define SEARCH_MAX_MATCHES 4096

void openSearchPrompt(void);
void closeSearchPrompt(void);
void performSearch(void);
void nextMatch(void);
void previousMatch(void);
void openReplacePrompt(void);
void replaceCurrentMatch(void);
int replaceAllMatches(void);
void clearSearchResults(void);
void refreshSearchMatches(void);
```

---

## 4. Multi-Buffer Manager & Split Panes (`include/buffer_manager.h`, `include/split.h`)
```c
int bufferManagerInit(void);
int bufferManagerOpen(const char *filename);
int bufferManagerClose(int index);
void bufferManagerNext(void);
void bufferManagerPrev(void);
int bufferManagerSwitchTo(int index);
FileBuffer *bufferManagerGetActive(void);
void bufferManagerSyncToGlobal(void);
void bufferManagerSyncFromGlobal(void);

void splitInit(void);
void splitSetMode(SplitMode mode);
SplitMode splitGetMode(void);
void splitSwitchPane(void);
int splitActivePane(void);
EditorPane *splitGetPane(int index);
```

---

## 5. Swarm Intelligence API (`include/swarm.h`)
```c
int swarmInit(void);
void swarmShutdown(void);
int swarmRegisterAgent(const char *name, SwarmAgentRole role);
int swarmCreateTask(const char *title, const char *description, const char *file, int line);
int swarmDispatchTask(int taskId);
int swarmSubmitProposal(int taskId, int agentId, const char *proposalDiff, int confidenceScore);
int swarmConsensusVote(int taskId, int agentId, int approve);
int swarmApplyProposal(int taskId);

int swarmGetAgentCount(void);
const SwarmAgent *swarmGetAgent(int index);
const SwarmAgent *swarmFindAgentById(int agentId);

int swarmGetTaskCount(void);
const SwarmTask *swarmGetTask(int index);
const SwarmTask *swarmFindTaskById(int taskId);

void swarmDashboardOpen(void);
void swarmDashboardClose(void);
int swarmDashboardIsActive(void);
```

---

## 6. Teamwork & Real-Time Collaboration API (`include/teamwork.h`)
```c
int teamworkInit(void);
void teamworkShutdown(void);
int teamworkConnect(const char *sessionName, const char *username);
void teamworkDisconnect(void);
int teamworkIsConnected(void);

int teamworkUpdateLocalCursor(const char *file, int x, int y);
int teamworkUpdateLocalSelection(int active, int sx, int sy, int ex, int ey);
int teamworkBroadcastMessage(const char *text);

int teamworkPeerCount(void);
const TeamPeer *teamworkGetPeer(int index);
const TeamPeer *teamworkFindPeerById(int peerId);
const TeamPeer *teamworkGetPeerAt(const char *file, int row, int col);

int teamworkAddRemotePeer(int id, const char *username, int colorIndex);
int teamworkUpdateRemoteCursor(int peerId, const char *file, int x, int y);

int teamworkMessageCount(void);
const TeamMessage *teamworkGetMessage(int index);
const char *teamworkPeerColorAnsi(int colorIndex);

void teamworkModalOpen(void);
void teamworkModalClose(void);
int teamworkModalIsActive(void);
```

---

## 7. Project Planning & Goal Engine API (`include/plan.h`)
```c
int planInit(void);
void planShutdown(void);
int planLoad(const char *path);
int planSave(const char *path);

int planAddGoal(const char *title, const char *desc, PlanCategory category, PlanPriority priority, const char *milestone);
int planCycleGoalStatus(int goalId);
int planSetGoalProgress(int goalId, int progress);
int planDeleteGoal(int goalId);

int planGetGoalCount(void);
const PlanGoal *planGetGoal(int index);
const PlanGoal *planFindGoalById(int goalId);

int planGetCompletedCount(void);
int planGetOverallProgress(void);
void planGetSummaryString(char *out, size_t outSize);

void planDashboardOpen(void);
void planDashboardClose(void);
int planDashboardIsActive(void);
```

---

## 8. Turbo Boost Performance Engine API (`include/boost.h`)
```c
int boostInit(void);
void boostShutdown(void);
int boostToggle(void);
void boostSetEnabled(int enabled);
int boostIsEnabled(void);

void boostMarkRowDirty(int rowIdx);
void boostMarkAllDirty(void);
void boostClearDirty(void);
int boostIsRowDirty(int rowIdx);

size_t boostCompressAnsi(const char *src, char *dst, size_t dstSize);
void *boostArenaAlloc(size_t size);
void boostArenaReset(void);

void boostRecordRender(long long durationUs, int totalRows, int skippedRows, int bytesBefore, int bytesAfter);
BoostStats boostGetStats(void);

void boostDashboardOpen(void);
void boostDashboardClose(void);
int boostDashboardIsActive(void);
```

---

## 9. Operating System Convergence API (`include/os.h`)
```c
int osInit(void);
void osShutdown(void);
OsDiagnostics osGetDiagnostics(void);
int osVerifySelfHosting(void);

void osDashboardOpen(void);
void osDashboardClose(void);
int osDashboardIsActive(void);
```
