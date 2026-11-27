/* Claw Real-Time Teamwork & Collaboration Modal View (Phase 15) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "teamwork.h"
#include "viewport.h"
#include "editor.h"
#include "input.h"
#include "render.h"

void teamworkModalOpen(void)
{
    teamworkUI.active = 1;
    teamworkUI.currentTab = 0;
    teamworkUI.selectedIndex = 0;
    teamworkUI.inputBuffer[0] = '\0';
    teamworkUI.inputLen = 0;
    if (teamworkIsConnected())
        snprintf(teamworkUI.statusMessage, sizeof(teamworkUI.statusMessage), "Connected to [%s] as %s", teamworkGetSessionName(), teamworkGetLocalUser());
    else
        snprintf(teamworkUI.statusMessage, sizeof(teamworkUI.statusMessage), "Disconnected. Press 'c' to connect.");
}

void teamworkModalClose(void)
{
    teamworkUI.active = 0;
    renderForceClear();
}

int teamworkModalIsActive(void)
{
    return teamworkUI.active;
}

void teamworkModalHandleKey(int key, int modifiers)
{
    (void)modifiers;
    if (!teamworkUI.active)
        return;

    if (key == 27) /* ESC */
    {
        teamworkModalClose();
        return;
    }

    if (key == '\t')
    {
        teamworkUI.currentTab = (teamworkUI.currentTab + 1) % 2;
        teamworkUI.selectedIndex = 0;
        return;
    }

    if (teamworkUI.currentTab == 1)
    {
        /* Chat Input Mode */
        if (key == '\r' || key == '\n')
        {
            if (teamworkUI.inputLen > 0)
            {
                teamworkBroadcastMessage(teamworkUI.inputBuffer);
                teamworkUI.inputBuffer[0] = '\0';
                teamworkUI.inputLen = 0;
                snprintf(teamworkUI.statusMessage, sizeof(teamworkUI.statusMessage), "Message sent.");
            }
            return;
        }
        else if (key == 127 || key == 8) /* Backspace */
        {
            if (teamworkUI.inputLen > 0)
            {
                teamworkUI.inputBuffer[--teamworkUI.inputLen] = '\0';
            }
            return;
        }
        else if (key >= 32 && key <= 126 && teamworkUI.inputLen + 1 < (int)sizeof(teamworkUI.inputBuffer))
        {
            teamworkUI.inputBuffer[teamworkUI.inputLen++] = (char)key;
            teamworkUI.inputBuffer[teamworkUI.inputLen] = '\0';
            return;
        }
    }
    else
    {
        /* Peers Tab */
        if (key == 'c')
        {
            if (!teamworkIsConnected())
            {
                teamworkConnect("Claw-Swarm-DevRoom", "TeamLead");
                snprintf(teamworkUI.statusMessage, sizeof(teamworkUI.statusMessage), "Connected to team room.");
            }
            else
            {
                teamworkDisconnect();
                snprintf(teamworkUI.statusMessage, sizeof(teamworkUI.statusMessage), "Disconnected from team session.");
            }
            return;
        }

        int count = teamworkPeerCount();
        if (key == ARROW_UP && teamworkUI.selectedIndex > 0)
            teamworkUI.selectedIndex--;
        else if (key == ARROW_DOWN && teamworkUI.selectedIndex + 1 < count)
            teamworkUI.selectedIndex++;
    }
}

void teamworkModalDraw(void)
{
    if (!teamworkUI.active)
        return;

    printf("\033[H\033[2J");
    printf("\033[1;37;42m === CLAW TEAMWORK & COLLABORATIVE SESSION (Phase 15) === \033[0m\r\n");

    printf("Room: [%s] | Local: \033[1m%s\033[0m | Status: %s\r\n",
           teamworkIsConnected() ? teamworkGetSessionName() : "None",
           teamworkGetLocalUser(),
           teamworkIsConnected() ? "\033[32mONLINE\033[0m" : "\033[31mOFFLINE\033[0m");

    printf("Tabs: [%s] [0: Collaborators (%d)] [%s] [1: Team Chat (%d)] \r\n",
           teamworkUI.currentTab == 0 ? "\033[7m" : "", teamworkPeerCount(),
           teamworkUI.currentTab == 1 ? "\033[7m" : "", teamworkMessageCount());
    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");

    int rowsLeft = 10;
    if (viewport.screenRows > 0)
    {
        rowsLeft = viewport.screenRows - 8;
        if (rowsLeft < 1) rowsLeft = 1;
    }

    if (teamworkUI.currentTab == 0)
    {
        /* Peers list */
        int count = teamworkPeerCount();
        if (count == 0)
        {
            printf("  (No peers connected. Press 'c' to connect to team session room)\r\n");
        }
        else
        {
            for (int i = 0; i < count && i < rowsLeft; i++)
            {
                const TeamPeer *p = teamworkGetPeer(i);
                if (!p) break;
                int isSel = (i == teamworkUI.selectedIndex);
                const char *col = teamworkPeerColorAnsi(p->colorIndex);
                printf("%s%c [ID:%d] %s %-16s \033[0m | File: %-20s | Cursor: (%d, %d)\033[0m\r\n",
                       isSel ? "\033[1;7m" : "  ",
                       isSel ? '>' : ' ',
                       p->id,
                       col,
                       p->username,
                       p->activeFile[0] ? p->activeFile : "(viewing project)",
                       p->cursorX + 1,
                       p->cursorY + 1);
            }
        }
    }
    else if (teamworkUI.currentTab == 1)
    {
        /* Chat messages */
        int count = teamworkMessageCount();
        int start = 0;
        if (count > rowsLeft - 2)
            start = count - (rowsLeft - 2);

        for (int i = start; i < count; i++)
        {
            const TeamMessage *m = teamworkGetMessage(i);
            if (!m) break;
            printf("  \033[90m[%s]\033[0m \033[1;36m%s\033[0m: %s\r\n", m->timestamp, m->sender, m->text);
        }

        printf("\r\n\033[1;33mMessage > \033[0m%s\033[7m \033[0m\r\n", teamworkUI.inputBuffer);
    }

    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");
    printf("\033[1mControls:\033[0m Tab: Switch Tab | c: Toggle Connect | Enter: Send Chat | Esc: Exit\r\n");
    printf("\033[33mStatus: %s\033[0m\r\n", teamworkUI.statusMessage);
}
