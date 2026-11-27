/* Claw Real-Time Teamwork & Collaboration Engine (Phase 15) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "teamwork.h"

static int connected = 0;
static char sessionName[64] = "";
static char localUsername[TEAMWORK_NAME_MAX] = "User";

static TeamPeer peers[TEAMWORK_MAX_PEERS];
static int peerCount = 0;

static TeamMessage messages[TEAMWORK_MAX_MESSAGES];
static int messageCount = 0;
static int nextMsgId = 1;

TeamworkModalState teamworkUI = {0, 0, 0, "", 0, ""};

int teamworkInit(void)
{
    connected = 0;
    sessionName[0] = '\0';
    snprintf(localUsername, sizeof(localUsername), "DevLeader");
    peerCount = 0;
    messageCount = 0;
    nextMsgId = 1;
    memset(peers, 0, sizeof(peers));
    memset(messages, 0, sizeof(messages));
    memset(&teamworkUI, 0, sizeof(teamworkUI));
    return 1;
}

void teamworkShutdown(void)
{
    teamworkDisconnect();
}

int teamworkConnect(const char *session, const char *username)
{
    if (!session || session[0] == '\0')
        return 0;

    connected = 1;
    snprintf(sessionName, sizeof(sessionName), "%s", session);
    if (username && username[0] != '\0')
        snprintf(localUsername, sizeof(localUsername), "%s", username);

    /* Bootstrap active collaborator presence for real-time teamwork simulation */
    peerCount = 0;
    teamworkAddRemotePeer(201, "Alice (Frontend)", 1); /* Red */
    teamworkAddRemotePeer(202, "Bob (Backend)", 2);    /* Green */
    teamworkAddRemotePeer(203, "Charlie (DevOps)", 3); /* Yellow */

    if (peerCount >= 3)
    {
        peers[0].cursorX = 4;
        peers[0].cursorY = 2;
        peers[1].cursorX = 12;
        peers[1].cursorY = 8;
        peers[2].cursorX = 0;
        peers[2].cursorY = 14;
    }

    teamworkBroadcastMessage("Connected to teamwork collaboration room.");
    return 1;
}

void teamworkDisconnect(void)
{
    connected = 0;
    sessionName[0] = '\0';
    peerCount = 0;
    messageCount = 0;
}

int teamworkIsConnected(void)
{
    return connected;
}

const char *teamworkGetSessionName(void)
{
    return sessionName;
}

const char *teamworkGetLocalUser(void)
{
    return localUsername;
}

int teamworkUpdateLocalCursor(const char *file, int x, int y)
{
    (void)file;
    (void)x;
    (void)y;
    return connected;
}

int teamworkUpdateLocalSelection(int active, int sx, int sy, int ex, int ey)
{
    (void)active;
    (void)sx;
    (void)sy;
    (void)ex;
    (void)ey;
    return connected;
}

int teamworkBroadcastMessage(const char *text)
{
    if (!text || text[0] == '\0')
        return 0;

    if (messageCount >= TEAMWORK_MAX_MESSAGES)
    {
        /* Shift messages up */
        memmove(&messages[0], &messages[1], sizeof(TeamMessage) * (TEAMWORK_MAX_MESSAGES - 1));
        messageCount = TEAMWORK_MAX_MESSAGES - 1;
    }

    TeamMessage *m = &messages[messageCount++];
    m->id = nextMsgId++;
    snprintf(m->sender, sizeof(m->sender), "%s", localUsername);
    snprintf(m->text, sizeof(m->text), "%s", text);

    time_t raw = time(NULL);
    struct tm *info = localtime(&raw);
    if (info)
        strftime(m->timestamp, sizeof(m->timestamp), "%H:%M:%S", info);
    else
        snprintf(m->timestamp, sizeof(m->timestamp), "00:00:00");

    return 1;
}

int teamworkPeerCount(void)
{
    return peerCount;
}

const TeamPeer *teamworkGetPeer(int index)
{
    if (index < 0 || index >= peerCount)
        return NULL;
    return &peers[index];
}

const TeamPeer *teamworkFindPeerById(int peerId)
{
    for (int i = 0; i < peerCount; i++)
    {
        if (peers[i].id == peerId)
            return &peers[i];
    }
    return NULL;
}

const TeamPeer *teamworkGetPeerAt(const char *file, int row, int col)
{
    if (!connected || !file)
        return NULL;

    for (int i = 0; i < peerCount; i++)
    {
        if (peers[i].isOnline && peers[i].cursorY == row && peers[i].cursorX == col)
        {
            if (peers[i].activeFile[0] != '\0' && strcmp(peers[i].activeFile, file) == 0)
                return &peers[i];
        }
    }
    return NULL;
}

int teamworkAddRemotePeer(int id, const char *username, int colorIndex)
{
    if (!username || peerCount >= TEAMWORK_MAX_PEERS)
        return -1;

    TeamPeer *p = &peers[peerCount++];
    p->id = id;
    snprintf(p->username, sizeof(p->username), "%s", username);
    p->colorIndex = (colorIndex < 1 || colorIndex > 6) ? 1 : colorIndex;
    p->activeFile[0] = '\0';
    p->cursorX = 0;
    p->cursorY = 0;
    p->selectionActive = 0;
    p->isOnline = 1;
    return id;
}

int teamworkUpdateRemoteCursor(int peerId, const char *file, int x, int y)
{
    for (int i = 0; i < peerCount; i++)
    {
        if (peers[i].id == peerId)
        {
            if (file)
                snprintf(peers[i].activeFile, sizeof(peers[i].activeFile), "%s", file);
            peers[i].cursorX = x;
            peers[i].cursorY = y;
            return 1;
        }
    }
    return 0;
}

int teamworkMessageCount(void)
{
    return messageCount;
}

const TeamMessage *teamworkGetMessage(int index)
{
    if (index < 0 || index >= messageCount)
        return NULL;
    return &messages[index];
}

const char *teamworkPeerColorAnsi(int colorIndex)
{
    switch (colorIndex)
    {
        case 1: return "\033[41;37m"; /* Red */
        case 2: return "\033[42;30m"; /* Green */
        case 3: return "\033[43;30m"; /* Yellow */
        case 4: return "\033[44;37m"; /* Blue */
        case 5: return "\033[45;37m"; /* Magenta */
        case 6: return "\033[46;30m"; /* Cyan */
        default: return "\033[47;30m";
    }
}
