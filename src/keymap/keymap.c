#include <string.h>

#include "input.h"
#include "keymap.h"

static KeyBinding bindings[KEYMAP_MAX_BINDINGS];
static int bindingCount = 0;

void keymapInit(void) {
  /* Default bindings matching the original hardcoded keys. */
  bindingCount = 0;

  bindings[bindingCount].action = CMD_SAVE;
  bindings[bindingCount].key = 's';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_GIT_ADD;
  bindings[bindingCount].key = 'g';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_GIT_RESTORE;
  bindings[bindingCount].key = 't';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_GIT_UNSTAGE;
  bindings[bindingCount].key = 'u';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_GIT_BLAME;
  bindings[bindingCount].key = 'b';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_LIST;
  bindings[bindingCount].key = 'l';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_RELOAD;
  bindings[bindingCount].key = 'k';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_INFO;
  bindings[bindingCount].key = 'i';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_HELLO;
  bindings[bindingCount].key = 'u';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_STATS;
  bindings[bindingCount].key = 'p';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_FORMAT;
  bindings[bindingCount].key = 'o';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_CLEAR_LOGS;
  bindings[bindingCount].key = 'd';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_LOG;
  bindings[bindingCount].key = 'e';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_MANAGER;
  bindings[bindingCount].key = 'm';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_TOGGLE;
  bindings[bindingCount].key = 'v';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_HEALTH;
  bindings[bindingCount].key = 'h';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_BUFFER_CLOSE;
  bindings[bindingCount].key = 'w';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PLUGIN_HELP;
  bindings[bindingCount].key = 'h';
  bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
  bindingCount++;

  bindings[bindingCount].action = CMD_QUIT;
  bindings[bindingCount].key = 'x';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_SEARCH;
  bindings[bindingCount].key = 'f';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_REPLACE;
  bindings[bindingCount].key = 'r';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_REPLACE_ALL;
  bindings[bindingCount].key = 'a';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_UNDO;
  bindings[bindingCount].key = 'z';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_REDO;
  bindings[bindingCount].key = 'y';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_NEXT_MATCH;
  bindings[bindingCount].key = 'n';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PREV_MATCH;
  bindings[bindingCount].key = 'p';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_DUPLICATE_LINE;
  bindings[bindingCount].key = 'd';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_MOVE_LINE_UP;
  bindings[bindingCount].key = ARROW_UP;
  bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
  bindingCount++;

  bindings[bindingCount].action = CMD_MOVE_LINE_DOWN;
  bindings[bindingCount].key = ARROW_DOWN;
  bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
  bindingCount++;

  bindings[bindingCount].action = CMD_COMMENT_LINE;
  bindings[bindingCount].key = '/';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_JOIN_LINES;
  bindings[bindingCount].key = 'j';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_UNINDENT;
  bindings[bindingCount].key = BACKTAB;
  bindings[bindingCount].modifiers = 0;
  bindingCount++;

  bindings[bindingCount].action = CMD_GOTO_BRACKET;
  bindings[bindingCount].key = ']';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_WORD_LEFT;
  bindings[bindingCount].key = ARROW_LEFT;
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_WORD_RIGHT;
  bindings[bindingCount].key = ARROW_RIGHT;
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_GOTO_LINE;
  bindings[bindingCount].key = 'g';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_BOOKMARK_TOGGLE;
  bindings[bindingCount].key = 'b';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_BOOKMARK_NEXT;
  bindings[bindingCount].key = ARROW_DOWN;
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_BOOKMARK_PREV;
  bindings[bindingCount].key = ARROW_UP;
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_BOOKMARK_CLEAR;
  bindings[bindingCount].key = 'c';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_QUICK_SWITCH;
  bindings[bindingCount].key = 'q';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_FILE_EXPLORER;
  bindings[bindingCount].key = 'e';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_WORKSPACE_OPEN;
  bindings[bindingCount].key = 'w';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_SESSION_SAVE;
  bindings[bindingCount].key = 's';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_SESSION_RESTORE;
  bindings[bindingCount].key = 'r';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_THEME_NEXT;
  bindings[bindingCount].key = 't';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_STATUSBAR_SETTINGS;
  bindings[bindingCount].key = '1';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_LAYOUT_SETTINGS;
  bindings[bindingCount].key = '2';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_THEME_MAKER;
  bindings[bindingCount].key = '3';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_THEME_MANAGER;
  bindings[bindingCount].key = '4';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_PROJECT_BUILD;
  bindings[bindingCount].key = 'b';
  bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
  bindingCount++;

  bindings[bindingCount].action = CMD_PROJECT_TEST;
  bindings[bindingCount].key = 't';
  bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
  bindingCount++;

  bindings[bindingCount].action = CMD_PROJECT_OUTPUT;
  bindings[bindingCount].key = 'o';
  bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
  bindingCount++;

  bindings[bindingCount].action = CMD_PROJECT_DIAGNOSTICS;
  bindings[bindingCount].key = 'd';
  bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
  bindingCount++;

  bindings[bindingCount].action = CMD_PROJECT_DIAGNOSTICS_NEXT;
  bindings[bindingCount].key = ARROW_DOWN;
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PROJECT_DIAGNOSTICS_PREVIOUS;
  bindings[bindingCount].key = ARROW_UP;
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PROJECT_DASHBOARD;
  bindings[bindingCount].key = 'p';
  bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
  bindingCount++;

  /* Phase 8 — IDE Foundation bindings */
  bindings[bindingCount].action = CMD_BUFFER_NEXT;
  bindings[bindingCount].key = '\t';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_BUFFER_PREV;
  bindings[bindingCount].key = '\t';
  bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
  bindingCount++;

  bindings[bindingCount].action = CMD_SPLIT_VERTICAL;
  bindings[bindingCount].key = '\\';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_SPLIT_HORIZONTAL;
  bindings[bindingCount].key = '-';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_PANE_SWITCH;
  bindings[bindingCount].key = 'o';
  bindings[bindingCount].modifiers = MOD_ALT;
  bindingCount++;

  bindings[bindingCount].action = CMD_TERMINAL_TOGGLE;
  bindings[bindingCount].key = '`';
  bindings[bindingCount].modifiers = MOD_CTRL;
  bindingCount++;

  bindings[bindingCount].action = CMD_SYMBOL_SEARCH;
  bindings[bindingCount].key = 's';
  bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
  bindingCount++;

  for (int i = 0; i < 9; i++)
  {
      if (bindingCount < KEYMAP_MAX_BINDINGS)
      {
          bindings[bindingCount].action = CMD_BUFFER_1 + i;
          bindings[bindingCount].key = '1' + i;
          bindings[bindingCount].modifiers = MOD_CTRL;
          bindingCount++;
      }
  }

  /* Phase 9 — Source Control Platform bindings */
  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_GIT_DASHBOARD;
      bindings[bindingCount].key = 'g';
      bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_GIT_DASHBOARD;
      bindings[bindingCount].key = '5';
      bindings[bindingCount].modifiers = MOD_ALT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_GIT_DIFF;
      bindings[bindingCount].key = 'k';
      bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_GIT_LOG;
      bindings[bindingCount].key = 'l';
      bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_GIT_COMMIT;
      bindings[bindingCount].key = 'c';
      bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_GIT_BRANCH;
      bindings[bindingCount].key = 'r';
      bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_GIT_STASH;
      bindings[bindingCount].key = 'z';
      bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
      bindingCount++;
  }

  /* Phase 11 — Intelligent IDE Services Default Bindings */
  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_LSP_COMPLETION;
      bindings[bindingCount].key = ' ';
      bindings[bindingCount].modifiers = MOD_CTRL;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_LSP_DEFINITION;
      bindings[bindingCount].key = ']';
      bindings[bindingCount].modifiers = MOD_CTRL;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_LSP_HOVER;
      bindings[bindingCount].key = 'k';
      bindings[bindingCount].modifiers = MOD_ALT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_LSP_REFERENCES;
      bindings[bindingCount].key = 'f';
      bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_LSP_CODE_ACTION;
      bindings[bindingCount].key = '\r';
      bindings[bindingCount].modifiers = MOD_ALT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_LSP_DIAGNOSTICS;
      bindings[bindingCount].key = '0';
      bindings[bindingCount].modifiers = MOD_ALT;
      bindingCount++;
  }

  /* Phase 12 — Advanced Platform Services Default Bindings */
  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_DAP_START_CONTINUE;
      bindings[bindingCount].key = KEY_F5;
      bindings[bindingCount].modifiers = 0;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_DAP_STOP;
      bindings[bindingCount].key = KEY_F5;
      bindings[bindingCount].modifiers = MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_DAP_PAUSE;
      bindings[bindingCount].key = KEY_F6;
      bindings[bindingCount].modifiers = 0;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_DAP_BREAKPOINT_TOGGLE;
      bindings[bindingCount].key = KEY_F9;
      bindings[bindingCount].modifiers = 0;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_DAP_STEP_OVER;
      bindings[bindingCount].key = KEY_F10;
      bindings[bindingCount].modifiers = 0;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_DAP_STEP_INTO;
      bindings[bindingCount].key = KEY_F11;
      bindings[bindingCount].modifiers = 0;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_DAP_STEP_OUT;
      bindings[bindingCount].key = KEY_F11;
      bindings[bindingCount].modifiers = MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_DAP_DASHBOARD;
      bindings[bindingCount].key = 'v';
      bindings[bindingCount].modifiers = MOD_ALT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_REMOTE_OPEN;
      bindings[bindingCount].key = 'u';
      bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_PROJECT_NEW;
      bindings[bindingCount].key = 'n';
      bindings[bindingCount].modifiers = MOD_ALT;
      bindingCount++;
  }

  /* Phase 13 — Claw Ecosystem Default Bindings */
  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_MARKETPLACE;
      bindings[bindingCount].key = 'm';
      bindings[bindingCount].modifiers = MOD_CTRL | MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_PACKAGE_MANAGER;
      bindings[bindingCount].key = 'm';
      bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
      bindingCount++;
  }

  /* Phase 14 — Swarm Intelligence Default Bindings */
  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_SWARM_DASHBOARD;
      bindings[bindingCount].key = 'w';
      bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
      bindingCount++;
  }

  /* Phase 15 — Teamwork & Collaboration Default Bindings */
  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_TEAMWORK_CHAT;
      bindings[bindingCount].key = 'c';
      bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
      bindingCount++;
  }

  /* Phase 16 — Project Planning & Goal Management Default Bindings */
  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_PLAN_DASHBOARD;
      bindings[bindingCount].key = 'p';
      bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
      bindingCount++;
  }

  /* Phase 17 — Turbo Boost Performance Default Bindings */
  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_BOOST_TOGGLE;
      bindings[bindingCount].key = 'b';
      bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
      bindingCount++;
  }

  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_BOOST_DASHBOARD;
      bindings[bindingCount].key = 't';
      bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
      bindingCount++;
  }

  /* Phase 18 — ClawOS System Diagnostics Default Bindings */
  if (bindingCount < KEYMAP_MAX_BINDINGS)
  {
      bindings[bindingCount].action = CMD_OS_SYSTEM_INFO;
      bindings[bindingCount].key = 'o';
      bindings[bindingCount].modifiers = MOD_ALT | MOD_SHIFT;
      bindingCount++;
  }
}

int keymapLookup(
    int key,
    int modifiers
) {
  for (int i = 0;
     i < bindingCount;
     i++)
{
    if (
        bindings[i].key == key &&
        bindings[i].modifiers == modifiers
    )
    {
        return bindings[i].action;
    }
}

return CMD_NONE;
}

/* Update an existing binding or append a new one, evicting colliding keys. */
static void keymapSetBinding(
    int action,
    int key,
    int modifiers
)
{
    for (int i = 0; i < bindingCount; )
    {
        if (bindings[i].action != action &&
            bindings[i].key == key &&
            bindings[i].modifiers == modifiers)
        {
            for (int j = i; j < bindingCount - 1; j++)
                bindings[j] = bindings[j + 1];
            bindingCount--;
        }
        else
        {
            i++;
        }
    }

    for (int i = 0; i < bindingCount; i++)
    {
        if (bindings[i].action == action)
        {
            bindings[i].key = key;
            bindings[i].modifiers = modifiers;
            return;
        }
    }

    if (bindingCount < KEYMAP_MAX_BINDINGS)
    {
        bindings[bindingCount].action = action;
        bindings[bindingCount].key = key;
        bindings[bindingCount].modifiers = modifiers;
        bindingCount++;
    }
}

int keymapLoad(const char *path) {
  /* Reuse the config-style parser from keymap/parser.c. */
  extern int keymapParseFile(
    const char *path,
    void (*setter)(
        int,
        int,
        int
    )
);
  return keymapParseFile(path, keymapSetBinding);
}
