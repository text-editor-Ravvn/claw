/* Claw Phase 14 Test Suite — Swarm Intelligence & Multi-Agent Protocol */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "swarm.h"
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

static void test_swarm_agent_registry(void)
{
    printf("[1/7] Testing Swarm Agent Registry & Roles...\n");

    int ok = swarmInit();
    assert(ok == 1);
    assert(swarmGetAgentCount() >= 5); /* Default bootstrapped agents */

    /* Register custom agent */
    int agentId = swarmRegisterAgent("Security-Bot-9", SWARM_ROLE_SECURITY);
    assert(agentId > 0);
    assert(swarmGetAgentCount() >= 6);

    const SwarmAgent *a = swarmFindAgentById(agentId);
    assert(a != NULL);
    assert(strcmp(a->name, "Security-Bot-9") == 0);
    assert(a->role == SWARM_ROLE_SECURITY);
    assert(a->status == SWARM_AGENT_IDLE);
    assert(a->reputationScore >= 90);
    assert(strcmp(swarmRoleName(a->role), "Security") == 0);

    printf("  -> Swarm Agent Registry tests PASSED.\n");
}

static void test_swarm_task_creation(void)
{
    printf("[2/7] Testing Swarm Task Creation & Tracking...\n");

    int taskId = swarmCreateTask("Audit buffer bounds in row.c", "Check row buffer reallocation", "src/buffer/row.c", 45);
    assert(taskId > 0);
    assert(swarmGetTaskCount() >= 1);

    const SwarmTask *t = swarmFindTaskById(taskId);
    assert(t != NULL);
    assert(strcmp(t->title, "Audit buffer bounds in row.c") == 0);
    assert(strcmp(t->targetFile, "src/buffer/row.c") == 0);
    assert(t->targetLine == 45);
    assert(t->status == SWARM_TASK_PENDING);
    assert(t->assignedAgentId == -1);
    assert(strcmp(swarmStatusName(t->status), "PENDING") == 0);

    printf("  -> Swarm Task Creation tests PASSED.\n");
}

static void test_swarm_task_dispatch(void)
{
    printf("[3/7] Testing Swarm Task Dispatch to Agents...\n");

    int taskId = swarmCreateTask("Optimize syntax highlight token cache", "Reduce highlight overhead", "src/highlight/highlight.c", 100);
    assert(taskId > 0);

    int ok = swarmDispatchTask(taskId);
    assert(ok == 1);

    const SwarmTask *t = swarmFindTaskById(taskId);
    assert(t != NULL);
    assert(t->status == SWARM_TASK_IN_PROGRESS);
    assert(t->assignedAgentId > 0);

    const SwarmAgent *agent = swarmFindAgentById(t->assignedAgentId);
    assert(agent != NULL);
    assert(agent->status == SWARM_AGENT_WORKING);

    printf("  -> Swarm Task Dispatch tests PASSED.\n");
}

static void test_swarm_proposal_submission(void)
{
    printf("[4/7] Testing Swarm Code Proposal Submission...\n");

    int taskId = swarmCreateTask("Refactor cursor bounds clamping", "Prevent negative column offset", "src/buffer/cursor.c", 20);
    assert(taskId > 0);
    swarmDispatchTask(taskId);

    const SwarmTask *t = swarmFindTaskById(taskId);
    assert(t != NULL);

    int agentId = t->assignedAgentId;
    const char *mockDiff = "@@ -20,2 +20,3 @@\n- cursor.x = col;\n+ if (col < 0) col = 0;\n+ cursor.x = col;";
    int ok = swarmSubmitProposal(taskId, agentId, mockDiff, 95);
    assert(ok == 1);

    t = swarmFindTaskById(taskId);
    assert(t->status == SWARM_TASK_PROPOSED);
    assert(t->confidenceScore == 95);
    assert(strstr(t->proposalDiff, "if (col < 0)") != NULL);

    printf("  -> Swarm Proposal Submission tests PASSED.\n");
}

static void test_swarm_consensus_voting(void)
{
    printf("[5/7] Testing Swarm Consensus Voting & Agreement...\n");

    int taskId = swarmCreateTask("Add bounds check to string_utils", "Check null pointers", "src/utils/string_utils.c", 10);
    swarmDispatchTask(taskId);
    const SwarmTask *t = swarmFindTaskById(taskId);
    swarmSubmitProposal(taskId, t->assignedAgentId, "+ if (!str) return 0;", 90);

    /* First agent self-approved in submitProposal; second approval triggers consensus */
    int ok = swarmConsensusVote(taskId, 101, 1);
    assert(ok == 1);

    t = swarmFindTaskById(taskId);
    assert(t->status == SWARM_TASK_APPROVED);
    assert(t->votesFor >= 2);

    printf("  -> Swarm Consensus Voting tests PASSED.\n");
}

static void test_swarm_apply_proposal(void)
{
    printf("[6/7] Testing Swarm Proposal Application & Completion...\n");

    int taskId = swarmCreateTask("Fix memory leak in test suite", "Free temporary buffers", "tests/buffer_test.c", 50);
    swarmDispatchTask(taskId);
    const SwarmTask *t = swarmFindTaskById(taskId);
    int agentId = t->assignedAgentId;
    swarmSubmitProposal(taskId, agentId, "+ free(tmp);", 98);
    swarmConsensusVote(taskId, 102, 1);

    int ok = swarmApplyProposal(taskId);
    assert(ok == 1);

    t = swarmFindTaskById(taskId);
    assert(t != NULL);
    assert(t->status == SWARM_TASK_APPLIED);

    /* Idempotency check: applying already applied proposal returns 0 */
    assert(swarmApplyProposal(taskId) == 0);

    const SwarmAgent *agent = swarmFindAgentById(agentId);
    assert(agent != NULL);
    assert(agent->tasksCompleted >= 1);
    assert(agent->status == SWARM_AGENT_IDLE);

    printf("  -> Swarm Proposal Application tests PASSED.\n");
}

static void test_swarm_ui_modal_controller(void)
{
    printf("[7/7] Testing Swarm Dashboard UI Modal Controller...\n");

    swarmDashboardOpen();
    assert(swarmDashboardIsActive() == 1);
    assert(swarmUI.currentTab == 0);

    /* Switch tabs */
    swarmDashboardHandleKey('\t', 0);
    assert(swarmUI.currentTab == 1);
    swarmDashboardHandleKey('\t', 0);
    assert(swarmUI.currentTab == 2);
    /* In tab 2, navigation works on proposals */
    swarmDashboardHandleKey(ARROW_DOWN, 0);
    assert(swarmUI.selectedIndex >= 0);
    swarmDashboardHandleKey('\t', 0);
    assert(swarmUI.currentTab == 0);

    /* Arrow down navigation */
    swarmDashboardHandleKey(ARROW_DOWN, 0);
    assert(swarmUI.selectedIndex <= swarmGetTaskCount());

    /* Close */
    swarmDashboardHandleKey(27, 0); /* ESC */
    assert(swarmDashboardIsActive() == 0);

    printf("  -> Swarm Dashboard UI tests PASSED.\n");
}

int main(void)
{
    printf("\n==================================================\n");
    printf("   Claw Phase 14 Test Suite (Swarm Intelligence)  \n");
    printf("==================================================\n");

    test_swarm_agent_registry();
    test_swarm_task_creation();
    test_swarm_task_dispatch();
    test_swarm_proposal_submission();
    test_swarm_consensus_voting();
    test_swarm_apply_proposal();
    test_swarm_ui_modal_controller();

    swarmShutdown();

    printf("\n==================================================\n");
    printf("   ALL PHASE 14 TESTS COMPLETED & PASSED!         \n");
    printf("==================================================\n\n");
    return 0;
}
