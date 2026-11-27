/* Claw Swarm Intelligence Dashboard View (Phase 14) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "swarm.h"
#include "viewport.h"
#include "editor.h"
#include "input.h"
#include "render.h"

static int swarmGetProposalTaskCount(void)
{
    int count = 0;
    int total = swarmGetTaskCount();
    for (int i = 0; i < total; i++)
    {
        const SwarmTask *t = swarmGetTask(i);
        if (t && t->proposalDiff[0] != '\0')
            count++;
    }
    return count;
}

static const SwarmTask *swarmGetProposalTaskByIndex(int propIndex)
{
    int count = 0;
    int total = swarmGetTaskCount();
    for (int i = 0; i < total; i++)
    {
        const SwarmTask *t = swarmGetTask(i);
        if (t && t->proposalDiff[0] != '\0')
        {
            if (count == propIndex)
                return t;
            count++;
        }
    }
    return NULL;
}

void swarmDashboardOpen(void)
{
    swarmUI.active = 1;
    swarmUI.currentTab = 0;
    swarmUI.selectedIndex = 0;
    swarmUI.scrollOffset = 0;
    snprintf(swarmUI.statusMessage, sizeof(swarmUI.statusMessage), "Swarm Active. Tab: Switch view | d: Dispatch | v: Vote | a: Apply");
}

void swarmDashboardClose(void)
{
    swarmUI.active = 0;
    renderForceClear();
}

int swarmDashboardIsActive(void)
{
    return swarmUI.active;
}

void swarmDashboardHandleKey(int key, int modifiers)
{
    (void)modifiers;
    if (!swarmUI.active)
        return;

    if (key == 27 || key == 'q') /* ESC or q */
    {
        swarmDashboardClose();
        return;
    }

    if (key == '\t')
    {
        swarmUI.currentTab = (swarmUI.currentTab + 1) % 3;
        swarmUI.selectedIndex = 0;
        swarmUI.scrollOffset = 0;
        return;
    }

    int totalItems = 0;
    if (swarmUI.currentTab == 0)
        totalItems = swarmGetTaskCount();
    else if (swarmUI.currentTab == 1)
        totalItems = swarmGetAgentCount();
    else if (swarmUI.currentTab == 2)
        totalItems = swarmGetProposalTaskCount();

    if (key == ARROW_UP)
    {
        if (swarmUI.selectedIndex > 0)
            swarmUI.selectedIndex--;
    }
    else if (key == ARROW_DOWN)
    {
        if (swarmUI.selectedIndex + 1 < totalItems)
            swarmUI.selectedIndex++;
    }
    else if (key == 'd')
    {
        /* Dispatch selected task */
        if (swarmUI.currentTab == 0 && swarmGetTaskCount() > 0)
        {
            const SwarmTask *t = swarmGetTask(swarmUI.selectedIndex);
            if (t)
            {
                if (swarmDispatchTask(t->id))
                    snprintf(swarmUI.statusMessage, sizeof(swarmUI.statusMessage), "Task #%d dispatched to agent swarm.", t->id);
                else
                    snprintf(swarmUI.statusMessage, sizeof(swarmUI.statusMessage), "Task #%d cannot be dispatched.", t->id);
            }
        }
    }
    else if (key == 'v')
    {
        /* Vote approve selected proposal */
        const SwarmTask *t = (swarmUI.currentTab == 2)
                                 ? swarmGetProposalTaskByIndex(swarmUI.selectedIndex)
                                 : swarmGetTask(swarmUI.selectedIndex);
        if (t && t->status == SWARM_TASK_PROPOSED)
        {
            swarmConsensusVote(t->id, 100, 1);
            snprintf(swarmUI.statusMessage, sizeof(swarmUI.statusMessage), "Consensus vote recorded for Task #%d.", t->id);
        }
    }
    else if (key == 'a')
    {
        /* Apply approved proposal */
        const SwarmTask *t = (swarmUI.currentTab == 2)
                                 ? swarmGetProposalTaskByIndex(swarmUI.selectedIndex)
                                 : swarmGetTask(swarmUI.selectedIndex);
        if (t && t->status == SWARM_TASK_APPROVED)
        {
            swarmApplyProposal(t->id);
            snprintf(swarmUI.statusMessage, sizeof(swarmUI.statusMessage), "Proposal #%d applied and merged successfully.", t->id);
        }
    }
}

void swarmDashboardDraw(void)
{
    if (!swarmUI.active)
        return;

    printf("\033[H\033[2J");
    printf("\033[1;37;44m === CLAW SWARM INTELLIGENCE DASHBOARD (Phase 14) === \033[0m\r\n");

    /* Tabs header */
    printf("Tabs: [%s] [0: Tasks (%d)] [%s] [1: Agents (%d)] [%s] [2: Proposals (%d)] \r\n",
           swarmUI.currentTab == 0 ? "\033[7m" : "", swarmGetTaskCount(),
           swarmUI.currentTab == 1 ? "\033[7m" : "", swarmGetAgentCount(),
           swarmUI.currentTab == 2 ? "\033[7m" : "", swarmGetProposalTaskCount());
    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");

    int rowsLeft = 10;
    if (viewport.screenRows > 0)
    {
        rowsLeft = viewport.screenRows - 7;
        if (rowsLeft < 1) rowsLeft = 1;
    }

    if (swarmUI.currentTab == 0)
    {
        /* Tasks List */
        int count = swarmGetTaskCount();
        if (count == 0)
        {
            printf("  (No tasks active in swarm. Press 'n' in editor or dispatch via API)\r\n");
        }
        else
        {
            for (int i = 0; i < count && i < rowsLeft; i++)
            {
                const SwarmTask *t = swarmGetTask(i);
                if (!t) break;
                int isSel = (i == swarmUI.selectedIndex);
                printf("%s%c [#%02d] %-28s | Status: %-11s | Agent: %d | Votes: +%d/-%d\033[0m\r\n",
                       isSel ? "\033[1;32;7m" : "  ",
                       isSel ? '>' : ' ',
                       t->id,
                       t->title,
                       swarmStatusName(t->status),
                       t->assignedAgentId,
                       t->votesFor,
                       t->votesAgainst);
            }
        }
    }
    else if (swarmUI.currentTab == 1)
    {
        /* Agents List */
        int count = swarmGetAgentCount();
        for (int i = 0; i < count && i < rowsLeft; i++)
        {
            const SwarmAgent *a = swarmGetAgent(i);
            if (!a) break;
            int isSel = (i == swarmUI.selectedIndex);
            printf("%s%c [ID:%d] %-18s | Role: %-10s | Rep: %3d%% | Done: %2d | %s\033[0m\r\n",
                   isSel ? "\033[1;36;7m" : "  ",
                   isSel ? '>' : ' ',
                   a->id,
                   a->name,
                   swarmRoleName(a->role),
                   a->reputationScore,
                   a->tasksCompleted,
                   a->status == SWARM_AGENT_IDLE ? "\033[32mIDLE\033[0m" : "\033[33mWORKING\033[0m");
        }
    }
    else if (swarmUI.currentTab == 2)
    {
        /* Proposals */
        int propCount = swarmGetProposalTaskCount();
        for (int p = 0; p < propCount && p < rowsLeft; p++)
        {
            const SwarmTask *t = swarmGetProposalTaskByIndex(p);
            if (!t) break;
            int isSel = (p == swarmUI.selectedIndex);
            printf("%s%c Task #%d [%s] Proposal: %s\033[0m\r\n",
                   isSel ? "\033[1;33;7m" : "  ",
                   isSel ? '>' : ' ',
                   t->id,
                   swarmStatusName(t->status),
                   t->proposalDiff);
        }
        if (propCount == 0)
            printf("  (No code proposals pending review)\r\n");
    }

    /* Footer */
    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");
    printf("\033[1mControls:\033[0m Tab: Switch Tab | Up/Down: Navigate | d: Dispatch | v: Vote | a: Apply | Esc: Exit\r\n");
    printf("\033[33mStatus: %s\033[0m\r\n", swarmUI.statusMessage);
}
