# Claw Complete Keymap & Keyboard Shortcuts Reference (Phases 1–18)

## Overview
Claw provides a unified, modal-aware keyboard mapping system. Default bindings are initialized in `src/keymap/keymap.c` and can be overridden at runtime via `keymaps/default.conf`, `keymaps/windows.conf`, or a workspace-local `.claw/keymap.conf` file. Setting a custom binding in a keymap file automatically evicts any conflicting `{key, modifiers}` assignment.

---

## Complete Default Shortcuts Matrix

### 1. File & Core Operations
| Shortcut | Action Name | Description |
|---|---|---|
| `Ctrl+S` | `save` | Save active buffer to disk (or open Save-As dialog if untitled) |
| `Ctrl+X` | `quit` | Exit Claw editor (prompts confirmation if unsaved changes exist in any open buffer) |
| `Alt+W` | `workspace_open` | Detect and open workspace root from current directory |
| `Alt+S` | `session_save` | Serialize current workspace session to `.claw/session.claw` |
| `Alt+R` | `session_restore` | Restore previous workspace session and cursor coordinates |

### 2. Navigation, Selection & Editing
| Shortcut | Action Name | Description |
|---|---|---|
| `Arrow Keys` | — | Navigate cursor up, down, left, right (UTF-8 & sticky `desiredX` aware) |
| `Shift+Arrows` | — | Dynamically extend text selection range (Up, Down, Left, Right) |
| `Shift+Home` / `Shift+End` | — | Extend selection to beginning / end of current line |
| `PageUp` / `PageDown` | `page_up` / `page_down` | Scroll cursor one viewport page up / down (`Shift+PageUp/Down` extends selection) |
| `Ctrl+Home` / `Ctrl+End` | `file_start` / `file_end` | Jump cursor to beginning / end of document (`Shift+` extends selection) |
| `Ctrl+A` (in Editor) | — | Select all text across entire document buffer |
| `Ctrl+Left` | `word_left` | Jump cursor one word to the left |
| `Ctrl+Right` | `word_right` | Jump cursor one word to the right |
| `Home` / `End` | — | Jump cursor to start / end of current line |
| `Alt+G` | `goto_line` | Open Go-To-Line prompt modal (`Ln:Col`) |
| `Alt+]` | `goto_bracket` | Jump to matching delimiter `()`, `[]`, `{}` |
| `Ctrl+Z` | `undo` | Undo last editing action (per-buffer isolated history) |
| `Ctrl+Y` | `redo` | Redo previously undone action (per-buffer isolated history) |
| `Alt+D` | `duplicate_line` | Duplicate current line directly below |
| `Alt+Shift+Up` / `Alt+Shift+Down` | `move_line_up` / `move_line_down` | Move current line up or down |
| `Alt+/` | `comment_line` | Toggle comment on current line |
| `Alt+J` | `join_lines` | Join current line with subsequent line |
| `Tab` | — | Smart indentation (4 spaces / tab stop) |
| `Shift+Tab` (`BackTab`) | `unindent` | Outdent / remove leading indentation spaces |
| `Backspace` / `Delete` | — | Delete previous / next char, smart backspace, or active selection |
| `Esc` | — | Close active modal/prompt, or clear active text selection / search highlights |
| *(Unbound by default)* | `copy` / `cut` / `paste` | Internal clipboard operations (bindable in `.claw/keymap.conf`) |

### 3. Search & Replace Workflows
| Shortcut | Action Name | Description |
|---|---|---|
| `Ctrl+F` | `search` | Open interactive search prompt (multi-match highlighted) |
| `Down` / `Ctrl+N` (in Search) | `next_match` | Jump to next search match while in search prompt |
| `Up` / `Ctrl+P` (in Search) | `prev_match` | Jump to previous search match while in search prompt |
| `Ctrl+R` | `replace` | Open interactive replace prompt (also switches from Search to Replace) |
| `Ctrl+A` (in Replace) | `replace_all` | Replace all occurrences in entire document (substrings & symbols) |
| `Ctrl+N` / `Ctrl+P` | `next_match` / `prev_match` | Jump between matches from normal editing mode |

### 4. Multi-Buffer, Split Panes & IDE Foundations
| Shortcut | Action Name | Description |
|---|---|---|
| `Ctrl+\` | `split_vertical` | Open / toggle vertical split (left/right) |
| `Ctrl+-` | `split_horizontal` | Open / toggle horizontal split (top/bottom) |
| `Alt+O` | `pane_switch` | Switch active focus between Pane 0 and Pane 1 |
| `Ctrl+W` | `buffer_close` | Close active split pane (or active buffer if unsplit) |
| `Ctrl+Tab` | `buffer_next` | Cycle to next open buffer in active pane |
| `Ctrl+Shift+Tab` | `buffer_prev` | Cycle to previous open buffer in active pane |
| `Ctrl+1` .. `Ctrl+9` | `buffer_1` .. `buffer_9` | Jump directly to buffer slot 1 through 9 |
| ``Ctrl+` `` | `terminal_toggle` | Toggle integrated bottom pseudo-terminal drawer |
| `Ctrl+Shift+S` | `symbol_search` | Open Symbol Navigator modal (jump to functions/types) |

### 5. Workspace, Tasks & Diagnostics
| Shortcut | Action Name | Description |
|---|---|---|
| `Alt+Q` | `quick_switch` | Open quick file switcher modal with fuzzy filter |
| `Alt+E` | `file_explorer` | Open workspace file explorer modal |
| `Alt+B` | `bookmark_toggle` | Toggle bookmark indicator (`*`) on current line |
| `Alt+Down` / `Alt+Up` | `bookmark_next` / `bookmark_prev` | Jump cyclically to next / previous bookmark |
| `Alt+C` | `bookmark_clear` | Clear all bookmarks across document |
| `Ctrl+Shift+B` | `project_build` | Run project build task (`make` / `cargo build`) |
| `Ctrl+Shift+T` | `project_test` | Run project test task (`make test` / `cargo test`) |
| `Ctrl+Shift+O` | `project_output` | View captured build and task output log |
| `Ctrl+Shift+D` | `project_diagnostics` | Open compiler diagnostics overlay |
| `Ctrl+Down` / `Ctrl+Up` | `project_diagnostics_next` / `project_diagnostics_previous` | Jump to next / previous build error in document |
| `Ctrl+Shift+P` | `project_dashboard` | Open comprehensive project dashboard |

### 6. Git Source Control Platform
| Shortcut | Action Name | Description |
|---|---|---|
| `Ctrl+Shift+G` / `Alt+5` | `git_dashboard` | Open interactive Git repository dashboard |
| `Ctrl+Shift+K` | `git_diff` | Open syntax-highlighted Git diff viewer |
| `Ctrl+Shift+L` | `git_log` | Open commit history log and patch inspector |
| `Ctrl+Shift+C` | `git_commit` | Open Git commit dialog with multi-line message |
| `Ctrl+Shift+R` | `git_branch` | Open Git branch switcher and creation modal |
| `Ctrl+Shift+Z` | `git_stash` | Open Git stash management modal |
| `Ctrl+G` | `git_add` | Stage active file in git index |
| `Ctrl+U` | `git_unstage` | Unstage active file from git index |
| `Ctrl+T` | `git_restore` | Discard working tree changes on active file |
| `Ctrl+B` | `git_blame` | Open Git blame view for current file |

### 7. Language Intelligence (LSP) & Debugger (DAP)
| Shortcut | Action Name | Description |
|---|---|---|
| `Ctrl+Space` | `lsp_completion` | Trigger code completion proposals popup |
| `Ctrl+]` | `lsp_definition` | Jump to symbol definition (rebindable e.g. to `F12` in `.claw/keymap.conf`) |
| `Alt+K` | `lsp_hover` | Show hover type signature and docstring popup |
| `Alt+Shift+F` | `lsp_references` | Find all references across project (rebindable e.g. to `Shift+F12` in `.claw/keymap.conf`) |
| `Alt+Enter` | `lsp_code_action` | Open code actions and quick-fix proposals |
| `Alt+0` | `lsp_diagnostics` | Display count of active document diagnostics |
| `F5` | `dap_start` / `dap_continue` | Start debugger session or continue execution |
| `Shift+F5` | `dap_stop` | Stop debugger session |
| `F6` | `dap_pause` | Pause running debug target |
| `F9` | `dap_breakpoint_toggle` | Toggle breakpoint on current line (`B` indicator) |
| `F10` | `dap_step_over` | Step over next instruction / line |
| `F11` | `dap_step_into` | Step into function call |
| `Shift+F11` | `dap_step_out` | Step out of current function |
| `Alt+V` | `dap_dashboard` | Open full DAP debugger dashboard |
| `Ctrl+Shift+U` | `remote_open` | Open remote file modal (`ssh://`, `https://`) |
| `Alt+N` | `project_new` | Open Project Scaffolding Wizard (C, Rust, Go, Python, Web) |
| `Ctrl+Shift+M` | `marketplace` | Open Extension & Package Marketplace |
| `Alt+Shift+M` | `package_manager` | Open Package Manager view |

### 8. Evolution Extensions (Phases 14–18)
| Shortcut | Action Name | Description |
|---|---|---|
| `Alt+Shift+W` | `swarm_dashboard` | Open Swarm Intelligence Dashboard (tasks, agents, voting) |
| `Alt+Shift+C` | `teamwork_chat` | Open Teamwork Collaboration & Chat modal |
| `Alt+Shift+P` | `plan_dashboard` | Open Project Planning & Roadmap Goal Dashboard |
| `Alt+Shift+B` | `boost_toggle` | Toggle Turbo Boost Engine on/off with status bar confirmation |
| `Alt+Shift+T` | `boost_dashboard` | Open Turbo Boost Performance Telemetry HUD |
| `Alt+Shift+O` | `os_info` | Open ClawOS Platform Convergence & Diagnostics Dashboard |

---

## Custom Keymap Configuration (`.claw/keymap.conf`)

Claw loads workspace-specific overrides from `.claw/keymap.conf` using `src/keymap/parser.c`. Each non-comment line uses the format:

```ini
action_name = [Modifier+]Key
```

### Modifiers (Case-Insensitive)
Modifiers may be combined in any order and case (e.g., `ctrl+shift+s`, `Alt+Shift+Up`):
- `Ctrl+` (`MOD_CTRL`)
- `Alt+` (`MOD_ALT`)
- `Shift+` (`MOD_SHIFT`)

### Supported Special Key Tokens
In addition to any single printable ASCII character (including `+`, e.g. `Ctrl++`), `keymapParseKey()` recognizes (case-insensitively):
- Navigation: `Up`, `Down`, `Left`, `Right`, `Home`, `End`, `PageUp` / `PgUp`, `PageDown` / `PgDn`
- Editing & Control: `Tab`, `BackTab`, `Space`, `Enter` / `Return`, `Esc` / `Escape`, `Backspace`, `Delete` / `Del`, `Insert` / `Ins`
- Function Keys: `F1`, `F2`, `F3`, `F4`, `F5`, `F6`, `F7`, `F8`, `F9`, `F10`, `F11`, `F12`

### Additional Action Names & Aliases in `parser.c`
Beyond the bindings listed in the matrix above, `src/keymap/parser.c` supports:
- **Clipboard & Navigation**: `copy`, `cut`, `paste`, `page_up`, `page_down`, `file_start`, `file_end`, `home`, `end`
- **Customization & Layout**: `theme_next`, `statusbar_settings`, `layout_settings`, `theme_maker`, `theme_manager`
- **Plugins**: `plugin_list`, `plugin_reload`, `plugin_info`, `plugin_hello`, `plugin_stats`, `plugin_format`, `plugin_stats_view`, `plugin_help`, `plugin_clear_logs`, `plugin_log`, `plugin_manager`, `plugin_toggle`, `plugin_health`
- **Action Aliases**: `dap_start` / `dap_continue`, `dap_breakpoint_toggle` / `dap_toggle_breakpoint`, `project_new` / `template_new`, `marketplace` / `marketplace_open`, `package_manager` / `marketplace_update`, `os_info` / `os_diagnostics`
- **Evolution Actions**: `swarm_dispatch`, `teamwork_peers`, `teamwork_toggle`, `goal_toggle`
