/* Claw Phase 16 Test Suite — Project Planning & Goal Management */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "plan.h"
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

static void test_plan_goal_creation(void)
{
    printf("[1/8] Testing Plan Goal Creation & Attributes...\n");

    int ok = planInit();
    assert(ok == 1);
    assert(planGetGoalCount() >= 5); /* Default evolutionary roadmap goals */

    int id = planAddGoal("Implement Differential ANSI Compositor", "Zero-copy line rendering", PLAN_CAT_PERF, PLAN_PRIO_CRITICAL, "v4.0");
    assert(id > 0);

    const PlanGoal *g = planFindGoalById(id);
    assert(g != NULL);
    assert(strcmp(g->title, "Implement Differential ANSI Compositor") == 0);
    assert(g->category == PLAN_CAT_PERF);
    assert(g->priority == PLAN_PRIO_CRITICAL);
    assert(g->status == PLAN_STATUS_TODO);
    assert(g->progress == 0);
    assert(strcmp(g->milestone, "v4.0") == 0);

    printf("  -> Plan Goal Creation tests PASSED.\n");
}

static void test_plan_status_lifecycle(void)
{
    printf("[2/8] Testing Goal Status Lifecycle Transitions...\n");

    int id = planAddGoal("Verification Lifecycle Test", "Test status cycling", PLAN_CAT_BUGFIX, PLAN_PRIO_MED, "v4.0");
    const PlanGoal *g = planFindGoalById(id);
    assert(g->status == PLAN_STATUS_TODO);

    /* Cycle: TODO -> IN_PROGRESS */
    planCycleGoalStatus(id);
    assert(g->status == PLAN_STATUS_IN_PROGRESS);

    /* Cycle: IN_PROGRESS -> REVIEW */
    planCycleGoalStatus(id);
    assert(g->status == PLAN_STATUS_REVIEW);

    /* Cycle: REVIEW -> DONE */
    planCycleGoalStatus(id);
    assert(g->status == PLAN_STATUS_DONE);
    assert(g->progress == 100);

    /* Cycle: DONE -> TODO */
    planCycleGoalStatus(id);
    assert(g->status == PLAN_STATUS_TODO);
    assert(g->progress == 0);

    printf("  -> Goal Status Lifecycle tests PASSED.\n");
}

static void test_plan_progress_calculation(void)
{
    printf("[3/8] Testing Goal Progress & Aggregate Percentage...\n");

    int id = planAddGoal("Progress Calculation", "Progress clamping test", PLAN_CAT_FEATURE, PLAN_PRIO_HIGH, "v4.0");

    planSetGoalProgress(id, 75);
    const PlanGoal *g = planFindGoalById(id);
    assert(g->progress == 75);
    assert(g->status == PLAN_STATUS_IN_PROGRESS);

    /* Progress over-limit clamped */
    planSetGoalProgress(id, 150);
    assert(g->progress == 100);
    assert(g->status == PLAN_STATUS_DONE);

    /* Progress under-limit clamped */
    planSetGoalProgress(id, -20);
    assert(g->progress == 0);

    int overall = planGetOverallProgress();
    assert(overall >= 0 && overall <= 100);

    int doneCount = planGetCompletedCount();
    assert(doneCount >= 1);

    printf("  -> Goal Progress tests PASSED.\n");
}

static void test_plan_summary_string(void)
{
    printf("[4/8] Testing Status Bar Plan Summary Formatting...\n");

    char summary[64];
    planGetSummaryString(summary, sizeof(summary));
    assert(strstr(summary, "Goals:") != NULL);
    assert(strstr(summary, "%") != NULL);

    printf("  -> Summary: %s\n", summary);
    printf("  -> Plan Summary Formatting tests PASSED.\n");
}

static void test_plan_file_persistence(void)
{
    printf("[5/8] Testing Plan Persistence (.claw/goals.conf Roundtrip)...\n");

    const char *tmpPath = ".claw_test_goals.tmp";
    int ok = planSave(tmpPath);
    assert(ok == 1);

    /* Verify file exists and has content */
    FILE *fp = fopen(tmpPath, "r");
    assert(fp != NULL);
    char buf[256];
    char *first = fgets(buf, sizeof(buf), fp);
    assert(first != NULL);
    fclose(fp);

    /* Test loading */
    int beforeCount = planGetGoalCount();
    int loaded = planLoad(tmpPath);
    assert(loaded > 0);
    assert(planGetGoalCount() == beforeCount);
    const PlanGoal *firstGoal = planGetGoal(0);
    assert(firstGoal != NULL);
    assert(firstGoal->key[0] != '\0');
    assert(firstGoal->title[0] != '\0');

    remove(tmpPath);
    printf("  -> Plan Persistence tests PASSED.\n");
}

static void test_plan_goal_deletion(void)
{
    printf("[6/8] Testing Goal Deletion & Array Compaction...\n");

    int id = planAddGoal("Goal to Delete", "Temporary goal", PLAN_CAT_CORE, PLAN_PRIO_LOW, "v4.0");
    int countBefore = planGetGoalCount();

    int ok = planDeleteGoal(id);
    assert(ok == 1);
    assert(planGetGoalCount() == countBefore - 1);
    assert(planFindGoalById(id) == NULL);

    printf("  -> Goal Deletion tests PASSED.\n");
}

static void test_plan_category_and_priority_names(void)
{
    printf("[7/8] Testing Category and Priority Label Resolvers...\n");

    assert(strcmp(planCategoryName(PLAN_CAT_CORE), "Core") == 0);
    assert(strcmp(planCategoryName(PLAN_CAT_PERF), "Perf") == 0);
    assert(strcmp(planPriorityName(PLAN_PRIO_CRITICAL), "CRIT") == 0);
    assert(strcmp(planStatusName(PLAN_STATUS_DONE), "DONE") == 0);

    printf("  -> Category and Priority Resolvers PASSED.\n");
}

static void test_plan_ui_modal_controller(void)
{
    printf("[8/8] Testing Plan Dashboard UI Modal Controller...\n");

    planDashboardOpen();
    assert(planDashboardIsActive() == 1);

    /* Tab: cycle category filter */
    planDashboardHandleKey('\t', 0);
    assert(planUI.filterCategory != -1);
    assert(planUI.selectedIndex == 0);

    /* Arrow down within filtered view */
    planDashboardHandleKey(ARROW_DOWN, 0);

    /* Space: cycle status of selected goal */
    planDashboardHandleKey(' ', 0);

    /* Reset filter to all */
    while (planUI.filterCategory != -1)
        planDashboardHandleKey('\t', 0);
    assert(planUI.filterCategory == -1);

    /* +/-: increase/decrease progress */
    planDashboardHandleKey('+', 0);
    planDashboardHandleKey('-', 0);

    /* Close */
    planDashboardHandleKey(27, 0); /* ESC */
    assert(planDashboardIsActive() == 0);

    printf("  -> Plan Dashboard UI Modal tests PASSED.\n");
}

int main(void)
{
    printf("\n==================================================\n");
    printf("    Claw Phase 16 Test Suite (Planning & Goals)   \n");
    printf("==================================================\n");

    test_plan_goal_creation();
    test_plan_status_lifecycle();
    test_plan_progress_calculation();
    test_plan_summary_string();
    test_plan_file_persistence();
    test_plan_goal_deletion();
    test_plan_category_and_priority_names();
    test_plan_ui_modal_controller();

    planShutdown();

    printf("\n==================================================\n");
    printf("    ALL PHASE 16 TESTS COMPLETED & PASSED!        \n");
    printf("==================================================\n\n");
    return 0;
}
