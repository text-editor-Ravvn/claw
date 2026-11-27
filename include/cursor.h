#ifndef CURSOR_H
#define CURSOR_H

typedef struct
{
    /* Zero-based column and row within the text buffer. */
    int x;
    int y;
    int desiredX;
} Cursor;

typedef struct
{
    int active;
    int startX;
    int startY;
    int endX;
    int endY;
} Selection;

extern Cursor cursor;
extern Selection selection;
extern int bracketMatchX;
extern int bracketMatchY;

/* Text selection functions */
void selectionClear(void);
void selectionStart(void);
void selectionUpdate(void);
int selectionIsActive(void);
int selectionContains(int row, int col);
void selectionDelete(void);

/* Move without allowing the cursor to leave the current document. */
void moveCursorLeft(void);
void moveCursorRight(void);
void moveCursorUp(void);
void moveCursorDown(void);

/* Word-based navigation (Ctrl+Left / Ctrl+Right). */
void moveCursorWordLeft(void);
void moveCursorWordRight(void);

/* Jump cursor to the matching bracket. */
void jumpToBracketMatch(void);

/* Line boundary and file navigation (Home / End / PageUp / PageDown / BOF / EOF). */
void moveCursorToStart(void);
void moveCursorToEnd(void);
void moveCursorPageUp(int pageSize);
void moveCursorPageDown(int pageSize);
void moveCursorToFileStart(void);
void moveCursorToFileEnd(void);

/* Internal clipboard operations (Copy / Cut / Paste). */
void clipboardCopy(void);
void clipboardCut(void);
void clipboardPaste(void);
const char *clipboardGetText(void);
void clipboardClear(void);

#endif