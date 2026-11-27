/* Claw Phase 15 Test Suite — Teamwork & Real-Time Collaboration */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "teamwork.h"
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

static void test_teamwork_session_connection(void)
{
    printf("[1/7] Testing Teamwork Session Connection & Disconnect...\n");

    int ok = teamworkInit();
    assert(ok == 1);
    assert(teamworkIsConnected() == 0);

    ok = teamworkConnect("Claw-Alpha-Room", "LeadArchitect");
    assert(ok == 1);
    assert(teamworkIsConnected() == 1);
    assert(strcmp(teamworkGetSessionName(), "Claw-Alpha-Room") == 0);
    assert(strcmp(teamworkGetLocalUser(), "LeadArchitect") == 0);

    teamworkDisconnect();
    assert(teamworkIsConnected() == 0);

    printf("  -> Teamwork Session Connection tests PASSED.\n");
}

static void test_teamwork_peer_registry(void)
{
    printf("[2/7] Testing Teamwork Peer Registry & Presence...\n");

    teamworkConnect("Dev-Session", "Alice");
    assert(teamworkPeerCount() >= 3); /* Bootstrapped remote peers */

    int customId = teamworkAddRemotePeer(99, "Dave (Security)", 4);
    assert(customId == 99);
    assert(teamworkPeerCount() >= 4);

    const TeamPeer *p = teamworkFindPeerById(99);
    assert(p != NULL);
    assert(strcmp(p->username, "Dave (Security)") == 0);
    assert(p->colorIndex == 4);
    assert(p->isOnline == 1);

    printf("  -> Teamwork Peer Registry tests PASSED.\n");
}

static void test_teamwork_cursor_sync(void)
{
    printf("[3/7] Testing Teamwork Remote Cursor Synchronization...\n");

    teamworkConnect("Collab-1", "Coder");
    int ok = teamworkUpdateRemoteCursor(201, "src/main.c", 15, 42);
    assert(ok == 1);

    const TeamPeer *p = teamworkFindPeerById(201);
    assert(p != NULL);
    assert(p->cursorX == 15);
    assert(p->cursorY == 42);
    assert(strcmp(p->activeFile, "src/main.c") == 0);

    printf("  -> Teamwork Remote Cursor tests PASSED.\n");
}

static void test_teamwork_peer_at_coordinates(void)
{
    printf("[4/7] Testing Peer Lookup at Document Coordinates (Multi-Cursor Rendering)...\n");

    teamworkConnect("Collab-2", "Coder");
    teamworkUpdateRemoteCursor(202, "src/editor/editor.c", 10, 25);

    /* Lookup peer at exact file, row, col */
    const TeamPeer *p = teamworkGetPeerAt("src/editor/editor.c", 25, 10);
    assert(p != NULL);
    assert(p->id == 202);

    /* Lookup peer at non-matching coordinate */
    const TeamPeer *none = teamworkGetPeerAt("src/editor/editor.c", 99, 99);
    assert(none == NULL);

    printf("  -> Peer Document Coordinate Lookup tests PASSED.\n");
}

static void test_teamwork_peer_colors(void)
{
    printf("[5/7] Testing Peer ANSI Color Badges...\n");

    const char *c1 = teamworkPeerColorAnsi(1);
    assert(strstr(c1, "41") != NULL); /* Red */

    const char *c2 = teamworkPeerColorAnsi(2);
    assert(strstr(c2, "42") != NULL); /* Green */

    const char *c6 = teamworkPeerColorAnsi(6);
    assert(strstr(c6, "46") != NULL); /* Cyan */

    printf("  -> Peer ANSI Color Badges tests PASSED.\n");
}

static void test_teamwork_broadcast_chat(void)
{
    printf("[6/7] Testing Teamwork Broadcast Messages & Chat History...\n");

    teamworkConnect("Room-X", "Bob");
    int initialCount = teamworkMessageCount();

    int ok = teamworkBroadcastMessage("Unit test verification in progress.");
    assert(ok == 1);
    assert(teamworkMessageCount() == initialCount + 1);

    const TeamMessage *m = teamworkGetMessage(teamworkMessageCount() - 1);
    assert(m != NULL);
    assert(strcmp(m->text, "Unit test verification in progress.") == 0);
    assert(m->timestamp[0] != '\0');

    printf("  -> Teamwork Broadcast Chat tests PASSED.\n");
}

static void test_teamwork_ui_modal_controller(void)
{
    printf("[7/7] Testing Teamwork UI Modal Controller...\n");

    teamworkModalOpen();
    assert(teamworkModalIsActive() == 1);
    assert(teamworkUI.currentTab == 0);

    /* Switch to chat tab */
    teamworkModalHandleKey('\t', 0);
    assert(teamworkUI.currentTab == 1);

    /* Type chat message */
    teamworkModalHandleKey('H', 0);
    teamworkModalHandleKey('i', 0);
    assert(strcmp(teamworkUI.inputBuffer, "Hi") == 0);

    /* Backspace */
    teamworkModalHandleKey(127, 0);
    assert(strcmp(teamworkUI.inputBuffer, "H") == 0);

    /* Enter sends message */
    teamworkModalHandleKey('\r', 0);
    assert(teamworkUI.inputBuffer[0] == '\0');

    /* Close */
    teamworkModalHandleKey(27, 0); /* ESC */
    assert(teamworkModalIsActive() == 0);

    printf("  -> Teamwork UI Modal Controller tests PASSED.\n");
}

int main(void)
{
    printf("\n==================================================\n");
    printf("     Claw Phase 15 Test Suite (Teamwork Engine)   \n");
    printf("==================================================\n");

    test_teamwork_session_connection();
    test_teamwork_peer_registry();
    test_teamwork_cursor_sync();
    test_teamwork_peer_at_coordinates();
    test_teamwork_peer_colors();
    test_teamwork_broadcast_chat();
    test_teamwork_ui_modal_controller();

    teamworkShutdown();

    printf("\n==================================================\n");
    printf("     ALL PHASE 15 TESTS COMPLETED & PASSED!       \n");
    printf("==================================================\n\n");
    return 0;
}
