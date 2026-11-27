#include <string.h>
#include "history.h"
#include "buffer.h"
#include "cursor.h"

extern Buffer buffer;
extern Cursor cursor;

#define HISTORY_SLOTS 33

typedef struct
{
    int used;
    int bufferId;
    EditAction undo[HISTORY_MAX];
    int undoCount;
    EditAction redo[HISTORY_MAX];
    int redoCount;
    int evicted;
} HistorySlot;

static HistorySlot slots[HISTORY_SLOTS] = {0};
static int currentSlotIdx = 0;
static int recordingEnabled = 1;

static HistorySlot *getActiveSlot(void)
{
    if (currentSlotIdx < 0 || currentSlotIdx >= HISTORY_SLOTS)
        currentSlotIdx = 0;
    slots[currentSlotIdx].used = 1;
    return &slots[currentSlotIdx];
}

void historyInitAll(void)
{
    memset(slots, 0, sizeof(slots));
    currentSlotIdx = 0;
    slots[0].used = 1;
    slots[0].bufferId = 0;
}

void historyInit(void)
{
    HistorySlot *slot = getActiveSlot();
    slot->undoCount = 0;
    slot->redoCount = 0;
    slot->evicted = 0;
}

void historySelectBuffer(int bufferId)
{
    for (int i = 0; i < HISTORY_SLOTS; i++)
    {
        if (slots[i].used && slots[i].bufferId == bufferId)
        {
            currentSlotIdx = i;
            return;
        }
    }

    for (int i = 0; i < HISTORY_SLOTS; i++)
    {
        if (!slots[i].used)
        {
            memset(&slots[i], 0, sizeof(slots[i]));
            slots[i].used = 1;
            slots[i].bufferId = bufferId;
            currentSlotIdx = i;
            return;
        }
    }

    /* Fallback if all slots are occupied: reuse slot 0. */
    memset(&slots[0], 0, sizeof(slots[0]));
    slots[0].used = 1;
    slots[0].bufferId = bufferId;
    currentSlotIdx = 0;
}

void historyRemoveBuffer(int bufferId)
{
    for (int i = 0; i < HISTORY_SLOTS; i++)
    {
        if (slots[i].used && slots[i].bufferId == bufferId)
        {
            memset(&slots[i], 0, sizeof(slots[i]));
            if (currentSlotIdx == i)
                currentSlotIdx = 0;
            return;
        }
    }
}

void historySetRecording(int enabled)
{
    recordingEnabled = enabled;
}

int historyIsRecording(void)
{
    return recordingEnabled;
}

static void pushUndoAction(EditAction action)
{
    if (!recordingEnabled)
        return;

    HistorySlot *slot = getActiveSlot();
    if (slot->undoCount >= HISTORY_MAX)
    {
        memmove(&slot->undo[0], &slot->undo[1],
                (size_t)(HISTORY_MAX - 1) * sizeof(EditAction));
        slot->undoCount = HISTORY_MAX - 1;
        slot->evicted = 1;
    }

    slot->undo[slot->undoCount++] = action;
    slot->redoCount = 0;
}

static void pushRedoAction(HistorySlot *slot, EditAction action)
{
    if (slot->redoCount >= HISTORY_MAX)
    {
        memmove(&slot->redo[0], &slot->redo[1],
                (size_t)(HISTORY_MAX - 1) * sizeof(EditAction));
        slot->redoCount = HISTORY_MAX - 1;
    }
    slot->redo[slot->redoCount++] = action;
}

void historyPushInsert(int row, int col, char ch)
{
    EditAction a = {ACTION_INSERT, row, col, ch};
    pushUndoAction(a);
}

void historyPushDelete(int row, int col, char ch)
{
    EditAction a = {ACTION_DELETE, row, col, ch};
    pushUndoAction(a);
}

void historyPushNewLine(int row, int col)
{
    EditAction a = {ACTION_NEWLINE, row, col, '\0'};
    pushUndoAction(a);
}

void historyPushJoin(int row, int col)
{
    EditAction a = {ACTION_JOIN, row, col, '\0'};
    pushUndoAction(a);
}

int historyUndo(void)
{
    HistorySlot *slot = getActiveSlot();
    if (slot->undoCount <= 0)
        return 0;

    if (!buffer.rows || buffer.numRows <= 0)
        return 0;

    EditAction action = slot->undo[slot->undoCount - 1];
    slot->undoCount--;

    pushRedoAction(slot, action);

    selectionClear();
    historySetRecording(0);

    if (action.type == ACTION_INSERT)
    {
        if (action.row >= 0 && action.row < buffer.numRows &&
            action.col >= 0 && action.col < buffer.rows[action.row].size)
        {
            cursor.y = action.row;
            cursor.x = action.col + 1;
            deleteChar();
        }
    }
    else if (action.type == ACTION_DELETE)
    {
        if (action.row >= 0 && action.row < buffer.numRows &&
            action.col >= 0 && action.col <= buffer.rows[action.row].size)
        {
            cursor.y = action.row;
            cursor.x = action.col;
            insertChar(action.ch);
        }
    }
    else if (action.type == ACTION_NEWLINE)
    {
        if (action.row >= 0 && action.row + 1 < buffer.numRows)
        {
            cursor.y = action.row + 1;
            cursor.x = 0;
            deleteChar();
        }
    }
    else if (action.type == ACTION_JOIN)
    {
        if (action.row >= 0 && action.row < buffer.numRows &&
            action.col >= 0 && action.col <= buffer.rows[action.row].size)
        {
            cursor.y = action.row;
            cursor.x = action.col;
            insertNewLine();
        }
    }

    historySetRecording(1);

    if (!slot->evicted && slot->undoCount == 0)
        buffer.modified = 0;

    return 1;
}

void historyRedo(void)
{
    HistorySlot *slot = getActiveSlot();
    if (slot->redoCount <= 0)
        return;

    if (!buffer.rows || buffer.numRows <= 0)
        return;

    EditAction action = slot->redo[slot->redoCount - 1];
    slot->redoCount--;

    selectionClear();
    historySetRecording(0);

    if (action.type == ACTION_INSERT)
    {
        if (action.row >= 0 && action.row < buffer.numRows &&
            action.col >= 0 && action.col <= buffer.rows[action.row].size)
        {
            cursor.y = action.row;
            cursor.x = action.col;
            insertChar(action.ch);
        }
    }
    else if (action.type == ACTION_DELETE)
    {
        if (action.row >= 0 && action.row < buffer.numRows &&
            action.col >= 0 && action.col < buffer.rows[action.row].size)
        {
            cursor.y = action.row;
            cursor.x = action.col + 1;
            deleteChar();
        }
    }
    else if (action.type == ACTION_NEWLINE)
    {
        if (action.row >= 0 && action.row < buffer.numRows &&
            action.col >= 0 && action.col <= buffer.rows[action.row].size)
        {
            cursor.y = action.row;
            cursor.x = action.col;
            insertNewLine();
        }
    }
    else if (action.type == ACTION_JOIN)
    {
        if (action.row >= 0 && action.row + 1 < buffer.numRows)
        {
            cursor.y = action.row + 1;
            cursor.x = 0;
            deleteChar();
        }
    }

    historySetRecording(1);

    if (slot->undoCount >= HISTORY_MAX)
    {
        memmove(&slot->undo[0], &slot->undo[1],
                (size_t)(HISTORY_MAX - 1) * sizeof(EditAction));
        slot->undoCount = HISTORY_MAX - 1;
        slot->evicted = 1;
    }
    slot->undo[slot->undoCount++] = action;
    buffer.modified = 1;
}
