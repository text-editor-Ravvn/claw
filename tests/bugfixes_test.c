#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <unistd.h>
#include "buffer.h"
#include "buffer_manager.h"
#include "cursor.h"
#include "history.h"
#include "search.h"
#include "viewport.h"
#include "config.h"
#include "fileio.h"
#include "input.h"
#include "boost.h"
#include "os.h"
#include "plan.h"
#include "package.h"
#include "split.h"

extern Buffer buffer;
extern Cursor cursor;
extern Viewport viewport;
extern SearchState searchState;

char *currentFile = NULL;
SplitLayout splitLayout = {0};
void highlightInit(void) {}
void gitRefreshStatus(const char *file) { (void)file; }

/* Stubs for standalone testing */
static char lastStatusMsg[256];
void editorSetStatusMessage(const char *message)
{
    if (message)
        snprintf(lastStatusMsg, sizeof(lastStatusMsg), "%s", message);
}

void pluginTriggerEvent(int event)
{
    (void)event;
}

int terminalIsActive(void)
{
    return 0;
}

int splitIsActive(void)
{
    return 0;
}

EditorPane *splitGetActivePane(void)
{
    return NULL;
}

typedef struct {
    int showLineNumbers;
} DummyLayout;
DummyLayout layoutState = {0};

typedef struct {
    int height;
} DummyTerminal;
DummyTerminal integratedTerminal = {0};

void test_search_replace_infinite_loop_prevention(void)
{
    printf("[1/4] Testing Search & Replace infinite loop prevention...\n");

    bufferInit();
    /* Set up a row with multiple instances of "cat" */
    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup("cat cat cat");
    buffer.rows[0].size = strlen(buffer.rows[0].chars);

    /* Search for "cat" */
    snprintf(searchState.query, sizeof(searchState.query), "cat");
    searchState.length = strlen(searchState.query);

    /* Replace with "cat dog" which contains "cat" */
    snprintf(searchState.replacement, sizeof(searchState.replacement), "cat dog");
    searchState.replacementLength = strlen(searchState.replacement);

    int count = replaceAllMatches();
    assert(count == 3);
    assert(strcmp(buffer.rows[0].chars, "cat dog cat dog cat dog") == 0);
    assert(buffer.rows[0].size == (int)strlen("cat dog cat dog cat dog"));
    assert(buffer.rows[0].hl == NULL); /* Highlight properly invalidated */

    bufferFree();
    clearSearchResults();
    printf("  -> Infinite loop prevention test PASSED.\n");
}

void test_search_replace_long_line_no_truncation(void)
{
    printf("[2/4] Testing Search & Replace long lines (>2048 bytes)...\n");

    bufferInit();
    /* Build a line with 3000 characters */
    char longLine[3001];
    memset(longLine, 'x', 3000);
    longLine[3000] = '\0';
    /* Put a match at the beginning and end */
    memcpy(longLine, "TARGET ", 7);
    memcpy(longLine + 2993, " TARGET", 7);

    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup(longLine);
    buffer.rows[0].size = 3000;

    snprintf(searchState.query, sizeof(searchState.query), "TARGET");
    searchState.length = strlen(searchState.query);

    snprintf(searchState.replacement, sizeof(searchState.replacement), "REPLACED");
    searchState.replacementLength = strlen(searchState.replacement);

    int count = replaceAllMatches();
    assert(count == 2);
    /* Ensure no truncation occurred: 3000 - 2*6 + 2*8 = 3004 bytes */
    assert(buffer.rows[0].size == 3004);
    assert(strncmp(buffer.rows[0].chars, "REPLACED ", 9) == 0);

    bufferFree();
    clearSearchResults();
    printf("  -> Long line test PASSED.\n");
}

void test_smart_backspace_undo_integrity(void)
{
    printf("[3/4] Testing Smart Backspace and Undo integrity...\n");

    bufferInit();
    historyInit();

    /* Put 4 spaces */
    insertChar(' ');
    insertChar(' ');
    insertChar(' ');
    insertChar(' ');

    assert(buffer.rows[0].size == 4);
    assert(cursor.x == 4);

    /* Undo once: should only undo the 4th space, leaving 3 spaces! */
    historyUndo();

    assert(buffer.rows[0].size == 3);
    assert(cursor.x == 3);

    /* Undo remaining spaces */
    historyUndo();
    assert(buffer.rows[0].size == 2);
    historyUndo();
    assert(buffer.rows[0].size == 1);
    historyUndo();
    assert(buffer.rows[0].size == 0);

    bufferFree();
    printf("  -> Smart Backspace undo integrity test PASSED.\n");
}

void test_viewport_scroll_jitter_prevention(void)
{
    printf("[4/4] Testing Viewport Scroll jitter prevention in narrow viewports...\n");

    viewport.screenRows = 24;
    viewport.screenCols = 15; /* Narrow screen / pane */
    viewport.gutterWidth = 0;
    viewport.rowOffset = 0;
    viewport.colOffset = 0;

    cursor.y = 0;
    cursor.x = 7;

    scrollEditor();
    int off1 = viewport.colOffset;

    /* Call scrollEditor again with same cursor position */
    scrollEditor();
    int off2 = viewport.colOffset;

    /* Offset must be stable, not oscillating */
    assert(off1 == off2);

    printf("  -> Viewport scroll jitter test PASSED.\n");
}

void test_search_operator_and_symbol_matching(void)
{
    printf("[5/8] Testing Search matching for operators, punctuation & symbols...\n");

    bufferInit();
    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup("int x = a->b + c.d == arr[0];");
    buffer.rows[0].size = (int)strlen(buffer.rows[0].chars);

    /* 1. Arrow operator -> */
    snprintf(searchState.query, sizeof(searchState.query), "->");
    searchState.length = strlen(searchState.query);
    performSearch();
    assert(searchState.matchCount == 1);
    assert(searchState.matchCols[0] == 9);

    /* 2. Plus operator + */
    snprintf(searchState.query, sizeof(searchState.query), "+");
    searchState.length = strlen(searchState.query);
    performSearch();
    assert(searchState.matchCount == 1);
    assert(searchState.matchCols[0] == 13);

    /* 3. Dot operator . */
    snprintf(searchState.query, sizeof(searchState.query), ".");
    searchState.length = strlen(searchState.query);
    performSearch();
    assert(searchState.matchCount == 1);
    assert(searchState.matchCols[0] == 16);

    /* 4. Equality operator == */
    snprintf(searchState.query, sizeof(searchState.query), "==");
    searchState.length = strlen(searchState.query);
    performSearch();
    assert(searchState.matchCount == 1);
    assert(searchState.matchCols[0] == 19);

    /* 5. Bracket [ */
    snprintf(searchState.query, sizeof(searchState.query), "[");
    searchState.length = strlen(searchState.query);
    performSearch();
    assert(searchState.matchCount == 1);
    assert(searchState.matchCols[0] == 25);

    /* 6. Substring match inside identifier "arr" -> "ar" */
    snprintf(searchState.query, sizeof(searchState.query), "ar");
    searchState.length = strlen(searchState.query);
    performSearch();
    assert(searchState.matchCount == 1);
    assert(searchState.matchCols[0] == 22);

    /* 7. Substring spanning spaces and punctuation "b + c" */
    snprintf(searchState.query, sizeof(searchState.query), "b + c");
    searchState.length = strlen(searchState.query);
    performSearch();
    assert(searchState.matchCount == 1);
    assert(searchState.matchCols[0] == 11);

    /* Replace -> with --> */
    snprintf(searchState.query, sizeof(searchState.query), "->");
    searchState.length = strlen(searchState.query);
    snprintf(searchState.replacement, sizeof(searchState.replacement), "-->");
    searchState.replacementLength = strlen(searchState.replacement);
    performSearch();
    assert(searchState.matchCount == 1);
    replaceCurrentMatch();
    assert(strstr(buffer.rows[0].chars, "a-->b") != NULL);

    bufferFree();
    clearSearchResults();
    printf("  -> Operator and symbol search test PASSED.\n");
}

void test_negative_cursor_and_bounds_safety(void)
{
    printf("[6/8] Testing Negative cursor coordinates and boundary safety...\n");

    bufferInit();

    /* Put some initial text */
    insertChar('h');
    insertChar('i');
    assert(buffer.rows[0].size == 2);

    /* Corrupt cursor coordinates to negative values */
    cursor.x = -10;
    cursor.y = -5;

    /* Functions must safely guard or clamp without crashing */
    insertChar('!');
    deleteChar();
    deleteForward();
    moveCursorRight();
    moveCursorWordLeft();
    moveCursorWordRight();
    moveCursorUp();
    moveCursorDown();

    /* Extreme positive cursor coordinates */
    cursor.x = 99999;
    cursor.y = 99999;

    insertChar('?');
    deleteChar();
    deleteForward();
    moveCursorRight();
    moveCursorWordLeft();
    moveCursorWordRight();
    moveCursorUp();
    moveCursorDown();

    bufferFree();
    printf("  -> Negative cursor and boundary safety test PASSED.\n");
}

void test_replace_current_match_bounds_safety(void)
{
    printf("[7/8] Testing ReplaceCurrentMatch out-of-bounds safety...\n");

    bufferInit();

    /* Set up an out-of-bounds match record */
    searchState.matchCount = 1;
    searchState.currentMatch = 0;
    searchState.matchRows[0] = 50;  /* buffer only has 1 row */
    searchState.matchCols[0] = 500;
    snprintf(searchState.query, sizeof(searchState.query), "target");
    searchState.length = strlen(searchState.query);
    snprintf(searchState.replacement, sizeof(searchState.replacement), "replacement");
    searchState.replacementLength = strlen(searchState.replacement);

    /* Must safely return without segfaulting */
    replaceCurrentMatch();

    /* Now valid row but col out of bounds */
    searchState.matchRows[0] = 0;
    searchState.matchCols[0] = 500;
    replaceCurrentMatch();

    bufferFree();
    clearSearchResults();
    printf("  -> ReplaceCurrentMatch out-of-bounds safety test PASSED.\n");
}

void test_fileio_and_search_refresh_safety(void)
{
    printf("[8/8] Testing FileIO NULL guards and line movement search refresh...\n");

    /* FileIO NULL guards */
    assert(openFile(NULL) == 0);
    assert(saveFile(NULL) == 0);

    /* Line movement search refresh */
    bufferInit();
    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup("alpha target");
    buffer.rows[0].size = strlen(buffer.rows[0].chars);

    /* Insert a second row at the end of the first line */
    cursor.y = 0;
    cursor.x = buffer.rows[0].size;
    insertNewLine();
    free(buffer.rows[1].chars);
    buffer.rows[1].chars = strdup("beta");
    buffer.rows[1].size = strlen(buffer.rows[1].chars);

    snprintf(searchState.query, sizeof(searchState.query), "target");
    searchState.length = strlen(searchState.query);
    performSearch();
    assert(searchState.matchCount == 1);
    assert(searchState.matchRows[0] == 0);

    /* Move line 0 down: row 0 becomes beta, row 1 becomes alpha target */
    cursor.y = 0;
    moveLineDown();
    assert(searchState.matchRows[0] == 1);

    bufferFree();
    clearSearchResults();
    printf("  -> FileIO and search refresh safety tests PASSED.\n");
}

void test_comment_toggle_search_refresh(void)
{
    printf("[9/9] Testing toggleCommentLine search refresh synchronization...\n");

    bufferInit();
    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup("alpha target");
    buffer.rows[0].size = strlen(buffer.rows[0].chars);

    snprintf(searchState.query, sizeof(searchState.query), "target");
    searchState.length = strlen(searchState.query);
    performSearch();
    assert(searchState.matchCount == 1);
    assert(searchState.matchRows[0] == 0);
    assert(searchState.matchCols[0] == 6);

    /* Comment line: becomes "// alpha target", match col shifts from 6 to 9 */
    cursor.y = 0;
    cursor.x = 0;
    toggleCommentLine();
    assert(searchState.matchCount == 1);
    assert(searchState.matchRows[0] == 0);
    assert(searchState.matchCols[0] == 9);

    /* Uncomment line: returns to "alpha target", match col shifts back to 6 */
    toggleCommentLine();
    assert(searchState.matchCount == 1);
    assert(searchState.matchRows[0] == 0);
    assert(searchState.matchCols[0] == 6);

    bufferFree();
    clearSearchResults();
    printf("  -> Comment toggle search refresh test PASSED.\n");
}

void test_vertical_scroll_underflow_and_bounds(void)
{
    printf("[10/10] Testing Vertical scroll offset underflow and row bounds...\n");

    bufferInit();
    viewport.rowOffset = 5;
    viewport.colOffset = 5;

    /* Negative cursor coordinates */
    cursor.y = -10;
    cursor.x = -20;
    scrollEditor();
    assert(viewport.rowOffset == 0);
    assert(viewport.colOffset == 0);

    /* Normal scrolling bounds check */
    cursor.y = 50;
    cursor.x = 30;
    scrollEditor();
    assert(viewport.rowOffset > 0);
    assert(viewport.colOffset > 0);

    /* Bring back cursor and ensure no underflow */
    cursor.y = -1;
    cursor.x = -1;
    scrollEditor();
    assert(viewport.rowOffset == 0);
    assert(viewport.colOffset == 0);

    bufferFree();
    printf("  -> Vertical scroll underflow and bounds test PASSED.\n");
}

void test_substring_replace_all(void)
{
    printf("[11/12] Testing replaceAllMatches() on substrings, operators & non-whole words...\n");

    bufferInit();
    /* Set up test text */
    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup("int arr[10]; int target_var = 5; p->val = calculate(a->x);");
    buffer.rows[0].size = strlen(buffer.rows[0].chars);

    /* 1. Replace substring 'ar' with 'xx' */
    snprintf(searchState.query, sizeof(searchState.query), "ar");
    searchState.length = strlen(searchState.query);
    snprintf(searchState.replacement, sizeof(searchState.replacement), "xx");
    searchState.replacementLength = strlen(searchState.replacement);

    int count = replaceAllMatches();
    assert(count == 3); /* 'ar' in 'arr', 'target', and 'var' */
    assert(strstr(buffer.rows[0].chars, "xxr[10]") != NULL);
    assert(strstr(buffer.rows[0].chars, "txxget_vxx") != NULL);

    /* 2. Replace operator '->' with '.' */
    snprintf(searchState.query, sizeof(searchState.query), "->");
    searchState.length = strlen(searchState.query);
    snprintf(searchState.replacement, sizeof(searchState.replacement), ".");
    searchState.replacementLength = strlen(searchState.replacement);

    count = replaceAllMatches();
    assert(count == 2);
    assert(strstr(buffer.rows[0].chars, "p.val") != NULL);
    assert(strstr(buffer.rows[0].chars, "a.x") != NULL);

    bufferFree();
    clearSearchResults();
    printf("  -> Substring and operator replaceAllMatches test PASSED.\n");
}

void test_text_selection_and_operations(void)
{
    printf("[12/12] Testing Text Selection and Deletion...\n");

    bufferInit();
    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup("Hello Beautiful World");
    buffer.rows[0].size = strlen(buffer.rows[0].chars);

    /* Test single line selection */
    selectionClear();
    assert(!selectionIsActive());

    cursor.x = 6;
    cursor.y = 0;
    selectionStart();

    cursor.x = 16;
    selectionUpdate();
    assert(selectionIsActive());
    assert(selectionContains(0, 6));
    assert(selectionContains(0, 15));
    assert(!selectionContains(0, 5));
    assert(!selectionContains(0, 16));

    /* Test deletion of selected range "Beautiful " */
    selectionDelete();
    assert(!selectionIsActive());
    assert(strcmp(buffer.rows[0].chars, "Hello World") == 0);
    assert(cursor.x == 6);
    assert(cursor.y == 0);

    /* Test multi-line selection deletion */
    insertNewLine();
    insertChar('A');
    insertChar('B');
    insertChar('C');
    assert(buffer.numRows == 2);

    /* Select from line 0 col 5 to line 1 col 2 */
    cursor.x = 5;
    cursor.y = 0;
    selectionStart();
    cursor.x = 2;
    cursor.y = 1;
    selectionUpdate();
    assert(selectionIsActive());
    assert(selectionContains(0, 5));
    assert(selectionContains(1, 0));
    assert(selectionContains(1, 1));
    assert(!selectionContains(1, 2));

    selectionDelete();
    assert(!selectionIsActive());
    assert(buffer.numRows == 1);
    assert(strcmp(buffer.rows[0].chars, "HelloCWorld") == 0);

    bufferFree();
    selectionClear();
    printf("  -> Text Selection and deletion tests PASSED.\n");
}

static KeyEvent readKeyFromSeq(const char *seq)
{
    int fds[2];
    assert(pipe(fds) == 0);
    int savedStdin = dup(STDIN_FILENO);
    assert(savedStdin >= 0);
    assert(dup2(fds[0], STDIN_FILENO) >= 0);
    close(fds[0]);

    size_t len = strlen(seq);
    assert(write(fds[1], seq, len) == (ssize_t)len);
    close(fds[1]);

    KeyEvent ev = readKey();

    assert(dup2(savedStdin, STDIN_FILENO) >= 0);
    close(savedStdin);
    return ev;
}

void test_csi_readkey_ctrl_and_shift_arrows(void)
{
    printf("[13/21] Testing CSI readKey Ctrl+Arrow & Shift+Arrow decoding...\n");

    KeyEvent ev = readKeyFromSeq("\033[1;5D");
    assert(ev.key == ARROW_LEFT && (ev.modifiers & MOD_CTRL));
    ev = readKeyFromSeq("\033[1;5C");
    assert(ev.key == ARROW_RIGHT && (ev.modifiers & MOD_CTRL));
    ev = readKeyFromSeq("\033[1;5A");
    assert(ev.key == ARROW_UP && (ev.modifiers & MOD_CTRL));
    ev = readKeyFromSeq("\033[1;5B");
    assert(ev.key == ARROW_DOWN && (ev.modifiers & MOD_CTRL));

    ev = readKeyFromSeq("\033[1;2D");
    assert(ev.key == ARROW_LEFT && (ev.modifiers & MOD_SHIFT));
    ev = readKeyFromSeq("\033[1;2C");
    assert(ev.key == ARROW_RIGHT && (ev.modifiers & MOD_SHIFT));
    ev = readKeyFromSeq("\033[1;2A");
    assert(ev.key == ARROW_UP && (ev.modifiers & MOD_SHIFT));
    ev = readKeyFromSeq("\033[1;2B");
    assert(ev.key == ARROW_DOWN && (ev.modifiers & MOD_SHIFT));

    ev = readKeyFromSeq("\033[1;2H");
    assert(ev.key == HOME_KEY && (ev.modifiers & MOD_SHIFT));
    ev = readKeyFromSeq("\033[1;2F");
    assert(ev.key == END_KEY && (ev.modifiers & MOD_SHIFT));

    printf("  -> CSI readKey Ctrl/Shift arrow tests PASSED.\n");
}

void test_selection_delete_and_undo(void)
{
    printf("[14/21] Testing selectionDelete + Undo integrity...\n");

    bufferInit();
    historyInit();
    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup("Hello World");
    buffer.rows[0].size = (int)strlen("Hello World");

    cursor.y = 0;
    cursor.x = 5;
    selectionStart();
    cursor.x = 11;
    selectionUpdate();
    assert(selectionIsActive());

    selectionDelete();
    assert(!selectionIsActive());
    assert(strcmp(buffer.rows[0].chars, "Hello") == 0);

    for (int i = 0; i < 6; i++)
        historyUndo();
    assert(strcmp(buffer.rows[0].chars, "Hello World") == 0);

    bufferFree();
    selectionClear();
    printf("  -> selectionDelete + Undo test PASSED.\n");
}

void test_move_cursor_up_down_oob_clamping(void)
{
    printf("[15/21] Testing moveCursorUp/Down OOB clamping...\n");

    bufferInit();
    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup("0123456789");
    buffer.rows[0].size = 10;
    insertNewLine();
    /* Row 1 is empty */
    cursor.y = 1;
    cursor.x = 0;
    moveCursorUp();
    assert(cursor.y == 0);

    /* Place cursor beyond row 1 length and move down */
    cursor.y = 0;
    cursor.x = 999;
    moveCursorDown();
    assert(cursor.y == 1);
    assert(cursor.x >= 0 && cursor.x <= buffer.rows[1].size);

    /* Move down at last row should clamp cleanly */
    moveCursorDown();
    assert(cursor.y == 1);
    assert(cursor.x >= 0 && cursor.x <= buffer.rows[1].size);

    /* Move up at row 0 with negative/OOB y should clamp cleanly */
    cursor.y = -5;
    cursor.x = -3;
    moveCursorUp();
    assert(cursor.y >= 0 && cursor.y < buffer.numRows);
    assert(cursor.x >= 0 && cursor.x <= buffer.rows[cursor.y].size);

    bufferFree();
    printf("  -> moveCursorUp/Down OOB clamping test PASSED.\n");
}

void test_search_empty_refresh_and_replace_regression(void)
{
    printf("[16/21] Testing replaceCurrentMatch/replaceAllMatches & empty refreshSearchMatches...\n");

    bufferInit();
    free(buffer.rows[0].chars);
    buffer.rows[0].chars = strdup("foo bar foo");
    buffer.rows[0].size = (int)strlen("foo bar foo");

    snprintf(searchState.query, sizeof(searchState.query), "foo");
    searchState.length = 3;
    refreshSearchMatches();
    assert(searchState.matchCount == 2);

    /* Empty query must clear matches */
    searchState.query[0] = '\0';
    searchState.length = 0;
    refreshSearchMatches();
    assert(searchState.matchCount == 0);

    /* Restore query and test replaceCurrentMatch + replaceAllMatches */
    snprintf(searchState.query, sizeof(searchState.query), "foo");
    searchState.length = 3;
    snprintf(searchState.replacement, sizeof(searchState.replacement), "baz");
    searchState.replacementLength = 3;
    refreshSearchMatches();
    assert(searchState.matchCount == 2);
    searchState.currentMatch = 0;
    replaceCurrentMatch();
    assert(strcmp(buffer.rows[0].chars, "baz bar foo") == 0);
    assert(replaceAllMatches() == 1);
    assert(strcmp(buffer.rows[0].chars, "baz bar baz") == 0);

    bufferFree();
    clearSearchResults();
    printf("  -> Empty refreshSearchMatches & replace tests PASSED.\n");
}

void test_buffer_manager_free_all_no_uaf(void)
{
    printf("[17/21] Testing bufferManagerFreeAll no-UAF...\n");

    bufferInit();
    bufferManagerInit();
    int b1 = bufferManagerNew("one.c");
    int b2 = bufferManagerNew("two.c");
    assert(b1 >= 0 && b2 >= 0);
    assert(bufferManagerCount() >= 2);

    bufferManagerFreeAll();
    assert(bufferManagerCount() == 0);
    /* Calling a second time must be safe and not UAF */
    bufferManagerFreeAll();
    assert(bufferManagerCount() == 0);

    bufferFree();
    printf("  -> bufferManagerFreeAll no-UAF test PASSED.\n");
}

void test_boost_compress_and_arena_regression(void)
{
    printf("[18/21] Testing boostCompressAnsi & boostArenaAlloc...\n");

    boostInit();
    boostArenaReset();

    const char *ansi = "\033[31m\033[31mHi\033[0m";
    char dst[64];
    size_t outLen = boostCompressAnsi(ansi, dst, sizeof(dst));
    assert(outLen > 0 && outLen < strlen(ansi));
    assert(strstr(dst, "Hi") != NULL);

    void *p1 = boostArenaAlloc(128);
    void *p2 = boostArenaAlloc(256);
    assert(p1 != NULL && p2 != NULL && p1 != p2);
    /* Oversized allocation must safely return NULL rather than overflow */
    void *pBig = boostArenaAlloc(BOOST_ARENA_SIZE + 1024);
    assert(pBig == NULL);

    boostShutdown();
    printf("  -> boostCompressAnsi & boostArenaAlloc test PASSED.\n");
}

void test_os_verify_self_hosting_regression(void)
{
    printf("[19/21] Testing osVerifySelfHosting...\n");

    osInit();
    int sh = osVerifySelfHosting();
    assert(sh == 0 || sh == 1);
    OsDiagnostics diag = osGetDiagnostics();
    assert(diag.osName[0] != '\0');
    osShutdown();

    printf("  -> osVerifySelfHosting test PASSED (selfHosting=%d).\n", sh);
}

void test_plan_load_empty_fields_regression(void)
{
    printf("[20/21] Testing planLoad empty fields handling...\n");

    const char *tmpPlan = "/tmp/claw_bugfix_plan_test.conf";
    FILE *f = fopen(tmpPlan, "w");
    assert(f != NULL);
    /* Goal line with empty cat, prio, status, milestone, assignee, description */
    fprintf(f, "GOAL-1|TitleOnly||||25|||\n");
    fclose(f);

    planInit();
    int loaded = planLoad(tmpPlan);
    assert(loaded == 1);
    assert(planGetGoalCount() == 1);
    const PlanGoal *g = planGetGoal(0);
    assert(g != NULL);
    assert(strcmp(g->title, "TitleOnly") == 0);
    assert(g->description[0] == '\0');
    assert(g->progress == 25);
    planShutdown();
    remove(tmpPlan);

    printf("  -> planLoad empty fields test PASSED.\n");
}

void test_package_extract_empty_signature_rejection(void)
{
    printf("[21/21] Testing packageExtractArchive empty-signature rejection...\n");

    const char *pkgPath = "/tmp/claw_bugfix_empty_sig.clawpkg";
    const char *outDir = "/tmp/claw_bugfix_pkg_out";
    FILE *f = fopen(pkgPath, "w");
    assert(f != NULL);
    fprintf(f, "CLAWPKG1\n");
    fprintf(f, "{\"name\":\"evil\",\"version\":\"1.0.0\",\"signature\":\"\"}\n");
    fclose(f);

    int rc = packageExtractArchive(pkgPath, outDir, "expected-secret-key");
    assert(rc == 0);
    remove(pkgPath);

    printf("  -> packageExtractArchive empty-signature rejection test PASSED.\n");
}

int main(void)
{
    printf("==================================================\n");
    printf("     Claw Bug Fixes Verification Test Suite       \n");
    printf("==================================================\n");

    test_search_replace_infinite_loop_prevention();
    test_search_replace_long_line_no_truncation();
    test_smart_backspace_undo_integrity();
    test_viewport_scroll_jitter_prevention();
    test_search_operator_and_symbol_matching();
    test_negative_cursor_and_bounds_safety();
    test_replace_current_match_bounds_safety();
    test_fileio_and_search_refresh_safety();
    test_comment_toggle_search_refresh();
    test_vertical_scroll_underflow_and_bounds();
    test_substring_replace_all();
    test_text_selection_and_operations();
    test_csi_readkey_ctrl_and_shift_arrows();
    test_selection_delete_and_undo();
    test_move_cursor_up_down_oob_clamping();
    test_search_empty_refresh_and_replace_regression();
    test_buffer_manager_free_all_no_uaf();
    test_boost_compress_and_arena_regression();
    test_os_verify_self_hosting_regression();
    test_plan_load_empty_fields_regression();
    test_package_extract_empty_signature_rejection();

    printf("==================================================\n");
    printf("        ALL BUG FIX TESTS PASSED!                 \n");
    printf("==================================================\n");
    return 0;
}
