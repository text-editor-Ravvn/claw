/* Claw Project Planning & Goal Dashboard Modal View (Phase 16) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plan.h"
#include "viewport.h"
#include "editor.h"
#include "input.h"
#include "render.h"

static int planGetFilteredCount(void)
{
    int total = planGetGoalCount();
    if (planUI.filterCategory < 0)
        return total;
    int count = 0;
    for (int i = 0; i < total; i++)
    {
        const PlanGoal *g = planGetGoal(i);
        if (g && (int)g->category == planUI.filterCategory)
            count++;
    }
    return count;
}

static const PlanGoal *planGetFilteredGoal(int filteredIndex)
{
    int total = planGetGoalCount();
    if (planUI.filterCategory < 0)
        return planGetGoal(filteredIndex);
    int count = 0;
    for (int i = 0; i < total; i++)
    {
        const PlanGoal *g = planGetGoal(i);
        if (g && (int)g->category == planUI.filterCategory)
        {
            if (count == filteredIndex)
                return g;
            count++;
        }
    }
    return NULL;
}

void planDashboardOpen(void)
{
    planUI.active = 1;
    planUI.selectedIndex = 0;
    planUI.scrollOffset = 0;
    planUI.filterCategory = -1;
    snprintf(planUI.statusMessage, sizeof(planUI.statusMessage), "Goals Active. Space: Cycle status | +/-: Progress | Tab: Filter | s: Save");
}

void planDashboardClose(void)
{
    planUI.active = 0;
    renderForceClear();
}

int planDashboardIsActive(void)
{
    return planUI.active;
}

void planDashboardHandleKey(int key, int modifiers)
{
    (void)modifiers;
    if (!planUI.active)
        return;

    if (key == 27 || key == 'q') /* ESC or q */
    {
        planDashboardClose();
        return;
    }

    if (key == '\t')
    {
        /* Cycle filter category: -1 -> 0 -> 1 -> 2 -> 3 -> 4 -> -1 */
        planUI.filterCategory++;
        if (planUI.filterCategory > 4)
            planUI.filterCategory = -1;
        planUI.selectedIndex = 0;
        return;
    }

    int count = planGetFilteredCount();
    if (key == ARROW_UP)
    {
        if (planUI.selectedIndex > 0)
            planUI.selectedIndex--;
    }
    else if (key == ARROW_DOWN)
    {
        if (planUI.selectedIndex + 1 < count)
            planUI.selectedIndex++;
    }
    else if (key == ' ')
    {
        /* Space: cycle status */
        if (count > 0)
        {
            const PlanGoal *g = planGetFilteredGoal(planUI.selectedIndex);
            if (g)
            {
                planCycleGoalStatus(g->id);
                snprintf(planUI.statusMessage, sizeof(planUI.statusMessage), "Goal %s status updated.", g->key);
            }
        }
    }
    else if (key == '+' || key == '=')
    {
        if (count > 0)
        {
            const PlanGoal *g = planGetFilteredGoal(planUI.selectedIndex);
            if (g)
            {
                planSetGoalProgress(g->id, g->progress + 10);
                snprintf(planUI.statusMessage, sizeof(planUI.statusMessage), "Goal %s progress: %d%%.", g->key, g->progress);
            }
        }
    }
    else if (key == '-')
    {
        if (count > 0)
        {
            const PlanGoal *g = planGetFilteredGoal(planUI.selectedIndex);
            if (g)
            {
                planSetGoalProgress(g->id, g->progress - 10);
                snprintf(planUI.statusMessage, sizeof(planUI.statusMessage), "Goal %s progress: %d%%.", g->key, g->progress);
            }
        }
    }
    else if (key == 's')
    {
        planSave(".claw/goals.conf");
        snprintf(planUI.statusMessage, sizeof(planUI.statusMessage), "Plan and goals saved to .claw/goals.conf");
    }
    else if (key == 'd')
    {
        if (count > 0)
        {
            const PlanGoal *g = planGetFilteredGoal(planUI.selectedIndex);
            if (g)
            {
                int id = g->id;
                planDeleteGoal(id);
                int newCount = planGetFilteredCount();
                if (planUI.selectedIndex >= newCount && planUI.selectedIndex > 0)
                    planUI.selectedIndex--;
                snprintf(planUI.statusMessage, sizeof(planUI.statusMessage), "Goal deleted.");
            }
        }
    }
}

void planDashboardDraw(void)
{
    if (!planUI.active)
        return;

    printf("\033[H\033[2J");
    printf("\033[1;37;45m === CLAW PROJECT PLANNING & ROADMAP GOAL DASHBOARD (Phase 16) === \033[0m\r\n");

    int pct = planGetOverallProgress();
    int done = planGetCompletedCount();
    int total = planGetGoalCount();

    /* Visual progress bar */
    char bar[32];
    int filled = (pct * 20) / 100;
    for (int i = 0; i < 20; i++)
        bar[i] = (i < filled) ? '#' : '-';
    bar[20] = '\0';

    printf("Overall Roadmap Progress: [%s] \033[1;32m%3d%%\033[0m | Completed: %d/%d goals\r\n", bar, pct, done, total);

    const char *filterName = (planUI.filterCategory < 0) ? "ALL" : planCategoryName((PlanCategory)planUI.filterCategory);
    printf("Category Filter: \033[1;36m[%s]\033[0m (Press Tab to cycle filter)\r\n", filterName);
    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");

    int rowsLeft = 10;
    if (viewport.screenRows > 0)
    {
        rowsLeft = viewport.screenRows - 9;
        if (rowsLeft < 1) rowsLeft = 1;
    }

    int filteredCount = planGetFilteredCount();
    for (int i = 0; i < filteredCount && i < rowsLeft; i++)
    {
        const PlanGoal *g = planGetFilteredGoal(i);
        if (!g) break;

        int isSel = (i == planUI.selectedIndex);

        const char *statusColor = "\033[33m"; /* yellow */
        if (g->status == PLAN_STATUS_DONE) statusColor = "\033[32m"; /* green */
        else if (g->status == PLAN_STATUS_REVIEW) statusColor = "\033[36m"; /* cyan */

        const char *prioColor = "\033[37m";
        if (g->priority == PLAN_PRIO_CRITICAL) prioColor = "\033[1;31m";
        else if (g->priority == PLAN_PRIO_HIGH) prioColor = "\033[35m";

        printf("%s%c [%s] %-28s | %s%-4s\033[0m | %s%-11s\033[0m | %3d%% | %s\033[0m\r\n",
               isSel ? "\033[1;7m" : "  ",
               isSel ? '>' : ' ',
               g->key,
               g->title,
               prioColor, planPriorityName(g->priority),
               statusColor, planStatusName(g->status),
               g->progress,
               g->milestone);
    }

    if (filteredCount == 0)
        printf("  (No goals match current filter)\r\n");

    printf("\033[90m--------------------------------------------------------------------------------\033[0m\r\n");
    printf("\033[1mControls:\033[0m Space: Cycle Status | +/-: Change Progress | Tab: Filter | s: Save | Esc: Exit\r\n");
    printf("\033[33mStatus: %s\033[0m\r\n", planUI.statusMessage);
}
