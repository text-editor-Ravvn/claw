# Claw

Claw is a modular terminal-first text editor and developer platform written in C.

Built on a scalable and extensible architecture, Claw delivers a fast, keyboard-driven editing experience while establishing the foundation for future developer tooling, workspace management, language services, and platform extensibility. The project is being developed as part of a larger initiative to build a Linux-based operating system from scratch.

The architecture is organized into independent systems responsible for text editing, rendering, file management, configuration, source control, extensibility, and future IDE services. This modular design enables Claw to evolve incrementally from a lightweight terminal editor into a complete developer platform while maintaining performance, simplicity, and maintainability.

Current development includes a complete editor foundation, productivity features, Git integration, and a runtime plugin framework. Future phases focus on advanced editing capabilities, workspace environments, project tooling, language intelligence, IDE services, and ecosystem expansion.

### Design Philosophy

> Provide modern developer capabilities while remaining lightweight, extensible, performant, and terminal-first.

---

## Current Status

|       Property     |                      Value                     |
|--------------------|------------------------------------------------|
| Current Version    | v4.0                                           |
| Active Phase       | All 18 Architecture Phases Completed           |
| Development Status | Production Ready / Complete Platform & ClawOS  |
| Completed Phases   | Phase 1 through Phase 18 (All 18 Phases Complete) |
| Current Focus      | Complete Developer Platform & Operating System Foundation |

### Summary

Claw has completed all 18 evolutionary architecture phases: Core Editor Foundation, Productivity Foundation, Developer Platform, Advanced Editing Layer, Workspace Environment, Customization Platform, Project Tooling, IDE Foundation, Source Control Platform, Language Ecosystem, Intelligent IDE Services (LSP), Advanced Platform Services (DAP, Remote VFS, Templates), Claw Ecosystem (.cpkg & Marketplace), Swarm Intelligence (/swarm), Real-Time Teamwork (/teamwork), Project Planning & Goal Management (/plan, /goal), Turbo Boost Performance Engine (/boost), and Claw Operating System Convergence (Phase 18). Claw is now a complete terminal-first developer platform and self-hosting operating system foundation.

### Completed Architecture Phases

✓ Phase 1 — Core Editor Foundation

✓ Phase 2 — Productivity Foundation

✓ Phase 3 — Developer Platform

✓ Phase 4 — Advanced Editing Layer

✓ Phase 5 — Workspace Environment

✓ Phase 6 — Customization Platform

✓ Phase 7 — Project Tooling

✓ Phase 8 — IDE Foundation

✓ Phase 9 — Source Control Platform

✓ Phase 10 — Language Ecosystem

✓ Phase 11 — Intelligent IDE Services

✓ Phase 12 — Advanced Platform Services

✓ Phase 13 — Claw Ecosystem

✓ Phase 14 — Swarm Intelligence Engine (`/swarm`)

✓ Phase 15 — Real-Time Teamwork & Collaboration (`/teamwork`)

✓ Phase 16 — Project Planning & Goal Management (`/plan`, `/goal`)

✓ Phase 17 — Turbo Boost Performance Engine (`/boost`)

✓ Phase 18 — Operating System Platform Convergence (ClawOS)

### Implemented Systems

- Core Editor Engine
- Text Buffer Engine
- Cursor Engine
- Rendering Engine
- Viewport Engine
- File I/O Layer
- Search Engine
- Search & Replace Engine
- Undo / Redo Engine
- Configuration System
- Keymap System
- Syntax Highlighting System
- Git Integration System
- Runtime Plugin Platform
- Plugin Manager
- Plugin Dashboard
- Status Bar System
- Advanced Editing Engine (Phase 4)
- Workspace Environment Engine (Phase 5)
- Session Management & Persistence (Phase 5)
- File Explorer & Quick Switcher (Phase 5)
- Bookmark Navigation System (Phase 5)
- Customization Platform & Theme Engine (Phase 6)
- Project Configuration & Tooling Engine (Phase 7)
- Task Runner & Output Capture System (Phase 7)
- Compiler Diagnostics Engine & Code Navigation (Phase 7)
- Project Dashboard (Phase 7)
- Multi-Buffer Manager & Split-Screen Panes (Phase 8)
- Integrated Terminal Drawer (Phase 8)
- Symbol Indexer & Code Navigation (Phase 8)
- Source Control Platform & Git Engine (Phase 9)
- Interactive Git Diff & Log Viewers (Phase 9)
- Repository Dashboard, Stash & Branch Managers (Phase 9)
- Inline Gutter Change Indicators (Phase 9)
- Language Ecosystem & Multi-Language Registry (Phase 10)
- Language-Aware Smart Indentation & Comment Engine (Phase 10)
- Language Server Protocol (LSP) Client & Transport Engine (Phase 11)
- Real-time Diagnostics & Gutter Severity Indicators (Phase 11)
- Context-Aware Code Completion Engine & Interactive Popup (Phase 11)
- Go-to-Definition & Workspace Symbol Cross-Reference Engine (Phase 11)
- Interactive Hover Documentation & Type Inspection Overlay (Phase 11)
- Find All References Multi-Buffer Search & Location Navigator (Phase 11)
- QuickFix & Refactoring Code Actions Modal (Phase 11)
- Debug Adapter Protocol (DAP) Engine & Multi-Session Debugger (Phase 12)
- Visual Breakpoint Management & Execution Pointer Gutter Indicators (Phase 12)
- Interactive Debugger Stepping Controls (Continue, Step In, Step Over, Step Out, Stop) (Phase 12)
- Debugger Dashboard (Call Stack, Local Variables, Scopes, Breakpoints) (Phase 12)
- Remote File System & Protocol Transport Layer (`claw://`, `sftp://`, `ssh://`) (Phase 12)
- Remote File Caching, Synchronization & Interactive Open Dialog (Phase 12)
- Project Scaffolding Engine (C, Python, Rust, Go, Web) & Interactive Wizard (Phase 12)
- Extension Packaging Engine (`.cpkg`), Manifest Parser & Validator (Phase 13)
- Cryptographic SHA-256 Engine & HMAC-SHA256 Digital Signatures (Phase 13)
- Extension Marketplace Catalogue, Search, Filtering & Lifecycle Manager (Phase 13)
- Interactive Extension Marketplace UI Modal & Search Mode (Phase 13)

## Current Objectives

### Completed Phase 6 — Customization Platform

#### Theme Engine
- Implement modular color theme loader and runtime palette manager
- Support 256-color and 24-bit TrueColor terminal rendering
- Provide built-in themes (claw-dark, monokai, solarized, nord, dracula)
- Support custom user-defined themes in `~/.config/claw/themes/`

#### UI Personalization
- Configurable status bar segments, formatting, and positions
- Customizable line number styling and gutter spacing
- Adjustable cursor styles (block, underline, bar)
- Runtime appearance switching without restarting the editor

#### Profile & Configuration System
- Named user configuration profiles (e.g., minimal, coding, presentation)
- Per-language style overrides and indentation definitions
- Hot-reloading of configuration files upon modification

### Completed Phase 7 — Project Tooling

- Project configuration discovery from .claw/project.conf
- Project metadata and command model
- Build command integration (Ctrl+Shift+B / project_build)
- Named project tasks using task.<name> = <command>
- Project test task runner (Ctrl+Shift+T / project_test)
- Captured build and task output view (Ctrl+Shift+O / project_output)
- Compiler diagnostics parsing for errors, warnings, notes, and fatal errors
- Interactive diagnostics navigation & jump-to-location (Ctrl+Shift+D, Enter)
- Project dashboard with metadata, tasks, output, and diagnostics summary (Ctrl+Shift+P)
- Tooling state reset and failed-project-load protection

### Completed Phase 8 — IDE Foundation

- Multiple file buffers and active buffer switching
- Split-screen editing architecture (horizontal and vertical panes)
- Integrated terminal environment and command runner
- Workspace file explorer panel
- Symbol navigation and code structure indexing
- Workspace-aware editing coordination

### Completed Phase 9 — Source Control Platform

- Interactive Git Diff viewer with syntax color coding (added/modified/removed/headers)
- Working tree vs staged index diff toggle with Tab / 't'
- Interactive Git Log viewer with commit history, authors, timestamps, and scrollable diff patch inspector
- Interactive Git Commit workflow modal with staged files count and commit message editor
- Branch management modal (list local/remote branches, active branch indicator, branch creation, branch switching, branch deletion)
- Git stash support (list stashes, pop, apply, drop, and interactive stash saving)
- Centralized Source Control Dashboard / Overview panel with section tabs (Staged, Unstaged, Untracked, Stashes) and single-key actions
- Real-time inline change / diff indicators in gutter (+ for added, ~ for modified, _ for deleted)
- Complete keyboard bindings: `Ctrl+Shift+G` (Dashboard), `Ctrl+Shift+K` (Diff), `Ctrl+Shift+L` (Log), `Ctrl+Shift+C` (Commit), `Ctrl+Shift+R` (Branch), `Ctrl+Shift+Z` (Stash)
- Full automated test suite in `tests/git_test.c` with zero memory leaks verified via AddressSanitizer (ASan) and UndefinedBehaviorSanitizer (UBSan)

### Completed Phase 10 — Language Ecosystem

- Comprehensive multi-language syntax registry supporting C, C++, Python, JavaScript, TypeScript, Rust, Go, Java, JSON, YAML, Markdown, Shell, HTML
- Dynamic runtime language registration via `highlightRegisterLanguage()` and querying APIs
- Dynamic language detection via file extensions, special filenames (`Makefile`, `Dockerfile`), and shebang lines (`#!/usr/bin/env python`, `#!/bin/bash`, `#!/usr/bin/node`)
- Full Python language support: keywords, builtins/types, single-line `#` comments, multiline docstrings (`"""` and `'''`), decimal/float/hex/binary/octal numbers, formatted strings
- JavaScript & TypeScript language support: keywords, type keywords, builtins, single-line `//` & block `/* */` comments, multiline template literals (`` `...` ``), and regular expression literals (`/pattern/flags`)
- Rust language support: keywords, standard types, macro invocation highlighting (`println!`, `vec!`, etc.), lifetime identifiers (`'a`, `'static`), and attributes (`#[derive(...)]`)
- Go language support: keywords, builtins/types, single-line and multi-line comments, and multiline raw string literals (`` `...` ``)
- Java and C++ expanded syntax highlighting definitions
- Structured data languages: JSON (literals, numbers, strings), YAML (keys, scalars, booleans, comments), and Markdown (headings `#`, codeblocks, blockquotes, lists, bold `**text**`, inline code, links `[text](url)`)
- Cross-row multi-line continuation state tracking (`hlOpenState`) with stack-safe iterative forward scanning across large documents
- Language-aware smart editing:
  - Language-specific comment toggling: `# ` for Python/YAML/Shell, `// ` for C/C++/JS/TS/Rust/Go/Java/JSON, `<!-- ... -->` for Markdown/HTML with automatic indentation alignment
  - Language-specific smart indentation on newline: `:` colon indentation for Python/YAML; `{` curly brace and bracket indentation for C/C++/JS/TS/Rust/Go/Java; comment-aware truncation outside quotes
- Buffer Manager and Status Bar dynamic language integration (`bufferManagerGetLanguage`, active language indicator in status bar)
- Comprehensive test suite in `tests/phase10_test.c` covering all 10 test suites with 100% pass rate and stack safety across deep files

### Completed Phase 11 — Intelligent IDE Services

- Language Server Protocol (LSP) client infrastructure with JSON-RPC 2.0 framing and Content-Length serialization
- Asynchronous language server lifecycle management (register, start, initialize, shutdown) for clangd, pyright, rust-analyzer, gopls, tsserver
- Document synchronization protocol (`textDocument/didOpen`, `textDocument/didChange`, `textDocument/didClose`)
- Diagnostics engine storing errors, warnings, info, and hints per file and line
- Inline gutter diagnostic indicators (`E` red for errors, `W` yellow for warnings, `I` cyan for info, `H` blue for hints)
- Context-aware code completion engine querying language keywords and workspace identifiers with fuzzy prefix filtering
- Interactive completion modal popup (`Ctrl+Space`) with category icons, details, and instant insertion
- Go-to-Definition provider (`Ctrl+]`) querying workspace symbols and active buffer declarations with automatic navigation
- Interactive hover documentation overlay (`Alt+K`) displaying symbol signatures, diagnostics, and documentation
- Find All References engine (`Alt+Shift+F`) scanning across open buffers and workspace files with scrollable reference browser
- Code Actions & Refactoring framework (`Alt+Enter`) with QuickFix suggestions, extract variable, and organize imports
- Comprehensive test suite in `tests/phase11_test.c` covering all 12 test suites with 100% pass rate

### Completed Phase 12 — Advanced Platform Services

- Debug Adapter Protocol (DAP) client infrastructure with JSON-RPC / DAP message serialization
- Interactive breakpoint management (toggle, list, remove, persistence)
- DAP gutter visual indicators: `●` red circle for active breakpoints, `▶` yellow arrow for execution pointer
- Multi-session debugger execution control (Start/Continue `F5`, Step Over `F10`, Step Into `F11`, Step Out `Shift+F11`, Stop `Shift+F5`)
- Call stack inspector and variable scopes viewer (Locals, Arguments, Globals)
- Centralized Debugger Dashboard modal (`Alt+V`) displaying thread state, call stack frames, and evaluated variables
- Remote VFS & File Transport Layer supporting `claw://`, `sftp://`, and `ssh://` URI protocols
- Remote URI parser and canonical formatter extracting scheme, user, host, port, and remote path
- Transparent remote file caching in `~/.claw/cache/remote/`, cache synchronization, and remote save
- Interactive Remote Open modal dialog (`Ctrl+Shift+U`) with path autocomplete and host connection validation
- Project Scaffolding Engine with built-in templates for C (C99/C11 Makefile), Python (Poetry/pyproject.toml), Rust (Cargo), Go (Go Modules), and Modern Web (HTML5/ES6)
- Interactive Project Creation Wizard (`Alt+N`) with template selector, project name prompt, and destination folder configuration
- Comprehensive test suite in `tests/phase12_test.c` covering all 12 test suites with 100% pass rate

### Completed Phase 13 — Claw Ecosystem

- RFC 6234 compliant standalone SHA-256 cryptographic hashing engine for file and buffer integrity verification
- HMAC-SHA256 digital signature generation and verification for authentic package distribution
- Structured package manifest parser (`claw-package.json`) and validator checking identifiers, semver versions, entrypoints, and dependencies
- Archive packaging format (`.cpkg`) bundling manifest, runtime scripts, and digital signature headers
- Extension Marketplace Catalogue featuring curated extensions across Themes, Languages, Tooling, LSP, and Productivity
- Fast case-insensitive marketplace search, keyword filtering, and category browsing
- Complete extension lifecycle management: install, upgrade/update, check updates, and uninstallation
- Interactive Extension Marketplace UI modal (`Ctrl+Shift+M`, Package Manager `Alt+Shift+M`) with category tab switching, search input mode (`/`), and single-key install/update commands
- Comprehensive test suite in `tests/phase13_test.c` covering all 13 test suites with 100% pass rate

## Completed Features

### Core Editor Foundation
- Modular editor architecture
- Event-driven editor workflow
- Centralized command dispatch system
- Clean subsystem separation
- Extensible component design
- POSIX-compatible implementation
- Low-memory document management
- Fast startup and lightweight execution

### Character Editing
- Character insertion at cursor position
- Backspace deletion
- Forward deletion using Delete key
- In-line text editing
- Dynamic row resizing
- Cursor-aware editing operations
- Real-time document updates

### Cursor Management
- Horizontal cursor movement
- Vertical cursor movement
- Boundary-aware navigation
- Row transition handling
- Cursor position tracking
- Column preservation during navigation
- Automatic cursor correction

### Multi-Line Editing
- New line creation
- Line splitting at cursor position
- Line merging with Backspace
- Dynamic row creation
- Dynamic row removal
- Multi-line document support
- Row allocation and cleanup

### Smart Editing Features
- Automatic indentation inheritance
- Smart indentation after opening braces
- Indentation-aware new line creation
- Foundation for bracket-aware editing
- Advanced editing architecture preparation
- Extensible editing command framework

### Text Buffer Management
- Dynamic memory allocation
- Row-based document storage
- Automatic buffer growth
- Efficient text manipulation
- Buffer modification tracking
- Active document management
- Document state preservation

### File Operations
- Open existing files
- Create new files
- Save files to disk
- Save-As workflow
- Filename tracking
- Persistent storage management
- Unsaved change detection
- Exit confirmation protection
- Automatic syntax re-detection after Save-As
- New file creation workflow

### Viewport & Scrolling
- Vertical scrolling
- Horizontal scrolling
- Cursor-aware viewport tracking
- Dynamic viewport updates
- Large file navigation support
- Terminal resize handling
- Viewport synchronization

### Search System
- Interactive search prompt
- Real-time search input
- Match discovery across document
- Search result highlighting
- Match counting
- Current match tracking
- Jump-to-match navigation
- Next match navigation
- Previous match navigation
- Search state management
- Search statistics display
- Automatic highlight clearing

### Search & Replace
- Replace current match
- Replace next match workflow
- Replace all matches
- Search persistence after replacement
- Match tracking after replacement
- Replacement statistics
- Search result preservation
- Automatic navigation after replacement
- Document-wide replacement support

### Undo / Redo System
- Undo character insertion
- Undo character deletion
- Undo line split operations
- Redo character insertion
- Redo character deletion
- Redo line split operations
- Multi-line history support
- Edit action recording
- Separate undo and redo stacks
- History management architecture

### Syntax Highlighting
- C language syntax highlighting
- Language-aware rendering
- File extension detection
- Language detection system
- Keyword highlighting
- Type keyword highlighting
- Number highlighting
- String highlighting
- Character literal highlighting
- Operator highlighting
- Single-line comment highlighting
- Multi-line comment highlighting
- Preprocessor directive highlighting
- ANSI color rendering
- Highlight cache management
- Extensible language definition architecture

### Rendering Engine
- Full-screen terminal rendering
- Cursor rendering
- Real-time screen refresh
- Welcome screen rendering
- Status bar rendering
- Search highlight rendering
- Syntax highlight rendering
- Dynamic viewport rendering
- ANSI escape sequence rendering
- Efficient screen updates

### User Interface
- Welcome screen
- Status bar
- Search prompt
- Replace prompt
- Save-As filename prompt
- Context-aware status messages
- File information display
- Cursor position display
- Search statistics display
- Editor feedback messages
- Unsaved changes warning system

### Terminal Support
- Raw terminal mode
- Real-time keyboard input
- Escape sequence processing
- Arrow key handling
- Control key handling
- Alt key handling
- POSIX terminal compatibility
- Safe terminal restoration
- Dynamic terminal resize support

### Configuration System
- INI-style configuration parser
- User configuration support
- XDG configuration support
- Local configuration fallback
- Layered configuration architecture
- Startup preference loading
- Configurable tab width
- Toggleable line numbers
- Toggleable status bar
- Toggleable welcome screen
- Runtime configuration management

### Keymap System
- Custom key binding support
- Multiple keymap profiles
- Keymap parser
- Command lookup system
- Dynamic key binding loading
- Default keymap registration
- Configurable editor shortcuts
- Command routing architecture

### Git Integration
- Git repository detection
- Repository root discovery
- Current branch identification
- Repository-aware startup
- Git status parsing
- Modified file detection
- Staged file detection
- Untracked file detection
- Git metadata refresh
- Repository validation
- Git command execution layer

### Git Operations
- Git Add integration
- Git Restore integration
- Git Unstage integration
- Git Blame integration
- Repository status refresh
- Git-aware workflows
- Safe Git command execution

### Git Blame Viewer
- Temporary blame file generation
- Read-only blame view
- Line ownership display
- Commit information display
- Author information display
- Return-to-editor workflow
- Repository-aware blame execution

### Plugin Platform
- Runtime plugin loading
- Dynamic module support
- Plugin API
- Plugin lifecycle management
- Plugin discovery system
- Plugin registration framework
- Third-party plugin support
- Custom command extensions
- Startup hooks
- Save hooks
- Search hooks
- Exit hooks
- Plugin configuration support

### Plugin Management
- Interactive Plugin Manager
- Plugin Dashboard
- Plugin list view
- Plugin details view
- Plugin status indicators
- Plugin enable/disable controls
- AutoLoad support
- Event hook controls
- Plugin reload support
- Plugin health monitoring
- Plugin health checks
- Plugin statistics tracking
- Loaded plugin counter
- Enabled plugin counter
- Disabled plugin counter
- Command execution statistics
- Plugin status reporting

### Included Plugins
- Hello Plugin
- Statistics Plugin
- Format Plugin

### Architecture & Infrastructure
- Modular source tree
- Layered subsystem architecture
- Event-driven plugin framework
- Editor service abstraction
- Shared utility layer
- Reusable rendering pipeline
- Extensible command architecture
- Scalable project structure
- Foundation for future IDE capabilities

### Advanced Editing Layer (Phase 4)
- Smart indentation engine
- Automatic indentation inheritance
- Context-aware indentation after braces
- Bracket matching and visual highlighting
- Auto-closing brackets and delimiters
- Smart delimiter skip logic
- Tab-to-space conversion
- Duplicate line operations (`Alt+D`)
- Move line up/down commands (`Shift+↑` / `Shift+↓`)
- Comment and uncomment support (`Alt+/`)
- Line join (`Alt+J`) and line split operations
- Smart backspace handling (indentation zone aware)
- Smart tab and unindent behavior (`Tab` / `Shift-Tab`)
- Line boundary navigation (`Home` / `End`)
- Word-based navigation (`Ctrl+←` / `Ctrl+→`)
- Bracket jump navigation (`Alt+]`)
- Indentation-aware new line creation
- Cursor-aware editing workflows
- Advanced line manipulation tools
- Editing productivity shortcuts
- Advanced editing command framework

### Phase 5 — Workspace Environment

- Workspace management system & dynamic root detection (.claw / .git)
- Workspace configuration system (`.claw/workspace.conf` & overrides)
- Recent files & workspace history tracker (MRU)
- Full session serialization & automatic restoration
- Go-to-line navigation workflow (`Alt+G` / `:line`)
- Comprehensive bookmark system with gutter indicator & cyclic jumping (`Alt+B`, `Alt+Down`, `Alt+Up`, `Alt+C`)
- Interactive Quick File Switcher modal (`Alt+Q`)
- Built-in Workspace File Explorer dashboard (`Alt+E`)
- Dynamic status bar workspace branding & bookmark statistics

### Phase 6 — Customization Platform

- Theme engine
- User-defined themes
- Color scheme management
- Appearance profiles
- Layout customization
- Status bar customization
- Syntax theme customization
- Runtime theme switching
- User preference profiles
- Advanced editor personalization

### Phase 7 — Project Tooling

- Project configuration discovery from .claw/project.conf
- Project metadata and command model
- Build command integration (Ctrl+Shift+B / project_build)
- Named project tasks using task.<name> = <command>
- Project test task runner (Ctrl+Shift+T / project_test)
- Captured build and task output panel (Ctrl+Shift+O / project_output)
- Compiler diagnostics parsing for errors, warnings, notes, and fatal errors
- Interactive diagnostics navigation & jump-to-location (Ctrl+Shift+D, Enter)
- Quick status-bar diagnostic cycling (Ctrl+Down / Ctrl+Up)
- Project dashboard overlay (Ctrl+Shift+P / project_dashboard)
- Tooling state reset and failed-project-load protection

## In Progress

### Phase 8 — IDE Foundation

- Multiple file buffers
- Split-screen editing
- Integrated terminal
- Mouse support
- File explorer
- Symbol navigation
- Code navigation framework
- Editor panels and views
- Workspace-aware editing
- IDE infrastructure foundation

### Phase 9 — Source Control Platform

- Git diff viewer
- Git log viewer
- Commit workflow integration
- Branch management
- Git stash support
- Repository dashboard
- Inline change indicators
- Advanced blame integration
- Source control visualization
- Repository workflow tools

### Phase 10 — Language Ecosystem

- Python language support
- Java language support
- JavaScript language support
- TypeScript language support
- Rust language support
- Go language support
- Markdown support
- JSON support
- YAML support
- Extensible language definition framework

### Phase 11 — Intelligent IDE Services

- Language Server Protocol (LSP) integration
- Code completion
- Diagnostics and error reporting
- Definition lookup
- Reference search
- Symbol indexing
- Code actions
- Refactoring framework
- Intelligent code navigation
- Language-aware developer tools

### Phase 12 — Advanced Platform Services

- Remote file editing
- Workspace synchronization
- Cross-platform packaging
- Integrated debugger
- Advanced extension services
- Project template system
- Workspace automation
- Development environment provisioning
- Advanced tooling infrastructure
- Platform service framework

### Phase 13 — Claw Ecosystem

- Plugin marketplace
- Community extension platform
- Third-party integration ecosystem
- Plugin discovery services
- Plugin distribution platform
- Collaborative development features
- AI-assisted development workflows
- Ecosystem management tools
- Community-driven extension support
- Complete developer platform experience

## Long-Term Vision

- Build a modern terminal-first development platform written entirely in C
- Deliver IDE-level capabilities while preserving the simplicity of a text editor
- Maintain exceptional performance, low memory usage, and fast startup times
- Provide a fully keyboard-driven development experience
- Create a modular architecture that remains easy to extend and maintain
- Support complete workspace-centric software development workflows
- Establish a powerful customization and configuration ecosystem
- Provide advanced project management and build automation capabilities
- Deliver first-class Git and source control integration
- Support a wide range of programming languages and development environments
- Integrate intelligent code navigation, diagnostics, and developer assistance
- Enable Language Server Protocol (LSP) powered development workflows
- Build a scalable plugin and extension ecosystem
- Create a community-driven marketplace for extensions and integrations
- Support remote development and distributed development environments
- Provide advanced tooling for professional software engineering workflows
- Offer seamless project navigation across small and large codebases
- Enable collaborative and ecosystem-driven platform growth
- Preserve transparency through clean, readable, and educational source code
- Maintain cross-platform compatibility across POSIX-compliant systems
- Remain independent of heavy frameworks and unnecessary dependencies
- Serve as both a production-ready development tool and a systems programming learning platform
- Continuously evolve through sustainable architectural improvements
- Bridge the gap between lightweight editors and full-featured IDEs
- Establish Claw as a complete developer platform rather than a standalone text editor

### End Goal

Claw aims to evolve from a lightweight terminal text editor into a complete developer ecosystem that combines the speed and simplicity of traditional editors with the power, extensibility, and workflow capabilities of modern integrated development environments, while remaining lightweight, modular, performant, and entirely written in C.

---

## Project Goals

### Core Objectives

- Build a modern terminal-first development platform written entirely in C
- Deliver a fast, lightweight, and reliable editing experience
- Maintain a modular, scalable, and maintainable architecture
- Provide a keyboard-first workflow optimized for developer productivity
- Preserve simplicity without sacrificing capability
- Support extensibility through plugins, configuration, and platform services
- Establish a strong foundation for long-term ecosystem growth

### Architecture Objectives

- Develop a clean separation between editor subsystems
- Maintain a highly modular component-based architecture
- Enable independent evolution of editor services and platform features
- Support scalable expansion through clearly defined development phases
- Reduce coupling between core editor functionality and platform extensions
- Ensure long-term maintainability and code quality
- Preserve architectural consistency across all phases of development

### Performance Objectives

- Maintain low memory consumption
- Deliver near-instant startup times
- Support efficient editing of large files
- Optimize rendering and viewport performance
- Minimize runtime overhead across editor subsystems
- Preserve responsiveness during intensive editing operations
- Maintain lightweight execution characteristics across all supported platforms

### Developer Experience Objectives

- Provide efficient editing and navigation workflows
- Deliver reliable search, replace, and document management capabilities
- Support advanced editing operations without increasing complexity
- Enable workspace-oriented development environments
- Improve project navigation and organization workflows
- Reduce friction in day-to-day software development tasks
- Create a productive terminal-based development experience

### Extensibility Objectives

- Support a robust plugin architecture
- Provide a stable public extension API
- Enable event-driven editor extensions
- Allow runtime feature expansion without modifying core systems
- Support community-driven feature development
- Create a scalable extension ecosystem
- Establish a foundation for a future plugin marketplace

### Source Control Objectives

- Provide repository-aware development workflows
- Integrate Git directly into the editing experience
- Support common version-control operations
- Improve repository visibility and status awareness
- Expand source-control tooling through dedicated platform services
- Reduce context switching between development tools

### Platform Objectives

- Support workspace-centric development workflows
- Provide project management and development tooling
- Enable multi-language development environments
- Establish IDE-level capabilities through modular services
- Support Language Server Protocol (LSP) integration
- Deliver intelligent development assistance
- Create a complete developer platform while preserving editor performance

### Educational Objectives

- Demonstrate modern systems programming practices in C
- Showcase modular software architecture design
- Provide practical examples of terminal application development
- Explore text editor internals and development workflows
- Serve as an educational open-source project
- Encourage learning through readable and maintainable source code

### Strategic Objectives

- Bridge the gap between lightweight editors and traditional IDEs
- Build a sustainable long-term development roadmap
- Maintain cross-platform POSIX compatibility
- Preserve independence from heavy external frameworks
- Encourage open-source collaboration and community participation
- Establish Claw as a modern, extensible, terminal-first development platform

### Guiding Principles

- Performance before complexity
- Simplicity before feature bloat
- Architecture before implementation shortcuts
- Extensibility through modular design
- Reliability through predictable behavior
- Productivity through efficient workflows
- Continuous improvement through incremental development
- Long-term maintainability over short-term convenience

---

## Project Structure

```text
claw/
├── include/
│   ├── bookmark.h                  Gutter bookmarks and cyclic navigation
│   ├── brackets.h                  Bracket matching, pairing, and auto-closing
│   ├── buffer.h                    Dynamic line buffer operations
│   ├── command.h                   Command dispatch registry and declarations
│   ├── config.h                    Configuration loader and settings structures
│   ├── cursor.h                    Cursor tracking and screen coordinates
│   ├── editor.h                    Global editor state and main event loop
│   ├── explorer.h                  Workspace file explorer definitions
│   ├── file_switcher.h             Quick file switcher modal interfaces
│   ├── fileio.h                    File reading, writing, and atomic save
│   ├── git.h                       Git status, branch, staging, and blame
│   ├── highlight.h                 Syntax highlighting and language tokens
│   ├── history.h                   Undo and redo history stacks
│   ├── indent.h                    Smart indentation and auto-indent engine
│   ├── input.h                     Terminal keyboard input and key decoding
│   ├── keymap.h                    Keymap binding profiles and lookup
│   ├── layout.h                    Dynamic screen layout and geometry
│   ├── plugin.h                    Plugin lifecycle, loader, and manager
│   ├── plugin_api.h                Public API surface exposed to plugins
│   ├── plugin_commands.h           Built-in plugin manager commands
│   ├── project.h                   Project discovery, build runner, diagnostics, and dashboard
│   ├── rawmode.h                   POSIX terminal raw mode setup and restore
│   ├── recent.h                    Recent files MRU tracker and persistence
│   ├── render.h                    Screen rendering pipeline and ANSI output
│   ├── search.h                    Text search, match navigation, and replace
│   ├── session.h                   Editor session serialization and recovery
│   ├── statusbar.h                 Status bar rendering and notifications
│   ├── theme.h                     Theme palettes and TrueColor/ANSI styling
│   ├── utils.h                     Shared string and path utilities
│   ├── viewport.h                  Scrolling and viewport bounds management
│   └── workspace.h                 Workspace root detection and management
│
├── src/
│   ├── brackets.c                  Bracket matching, pairing, auto-close logic
│   ├── indent.c                    Context-aware indentation and auto-indent
│   ├── main.c                      Application entry point
│   │
│   ├── buffer/
│   │   ├── buffer.c                Text insertion, deletion, and row management
│   │   ├── cursor.c                Cursor positioning and viewport synchronization
│   │   └── row.c                   Row memory management, line split/merge
│   │
│   ├── command/
│   │   └── command.c               Command routing and centralized dispatch
│   │
│   ├── config/
│   │   └── config.c                INI parser and multi-tier config loader
│   │
│   ├── editor/
│   │   └── editor.c                Editor lifecycle, event loop, and view coordination
│   │
│   ├── fileio/
│   │   └── fileio.c                File reading, writing, and Save-As handling
│   │
│   ├── git/
│   │   └── git.c                   Git status detection, blame, and stage/unstage
│   │
│   ├── highlight/
│   │   └── highlight.c             Syntax highlighting tokenizer and ANSI styling
│   │
│   ├── history/
│   │   └── history.c               Multi-level undo/redo state restoration
│   │
│   ├── input/
│   │   ├── input.c                 Key decoding, escape sequences, and shortcuts
│   │   └── rawmode.c               POSIX termios raw mode initialization
│   │
│   ├── keymap/
│   │   ├── keymap.c                Keymap table registry and lookup
│   │   └── parser.c                Keymap configuration file parsing
│   │
│   ├── layout/
│   │   └── layout.c                Screen layout geometry and view dimensions
│   │
│   ├── plugin/
│   │   ├── plugin.c                Plugin runtime engine and event hooks
│   │   ├── plugin_api.c            C API functions exposed to runtime plugins
│   │   ├── plugin_commands.c       Interactive plugin manager action handlers
│   │   ├── plugin_loader.c         Dynamic shared object discovery and loading
│   │   └── plugin_manager.c        Plugin dashboard UI and health diagnostics
│   │
│   ├── render/
│   │   └── render.c                Full terminal screen renderer and UI overlays
│   │
│   ├── search/
│   │   └── search.c                Search prompt, match highlighting, and replace
│   │
│   ├── theme/
│   │   └── theme.c                 Color themes, palette parsing, and TrueColor
│   │
│   ├── ui/
│   │   └── statusbar.c             Status bar formatting and notifications
│   │
│   ├── utils/
│   │   └── string_utils.c          String manipulation, path normalization helpers
│   │
│   ├── viewport/
│   │   └── viewport.c              Scrolling bounds and resize adjustments
│   │
│   └── workspace/
│       ├── bookmark.c              Line bookmark toggling and cyclic jump
│       ├── explorer.c              Interactive workspace tree file explorer
│       ├── file_switcher.c         Quick fuzzy/substring file switcher modal
│       ├── project.c               Project tooling, task runner, diagnostics, and dashboard
│       ├── recent.c                MRU recent files tracking and file persistence
│       ├── session.c               Session state serialization and restoration
│       └── workspace.c             Workspace root discovery and directory scanning
│
├── plugins/
│   ├── hello_plugin.c              Sample greeting plugin
│   ├── stats_plugin.c              Editor statistics and word count plugin
│   └── format_plugin.c             Code indentation and formatting plugin
│
├── config/
│   ├── claw.conf                   User configuration file
│   ├── default.conf                Built-in default settings
│   ├── recent.txt                  Persisted recent files list
│   └── workspace.default.conf      Default workspace template
│
├── keymaps/
│   ├── default.conf                Default keymap bindings
│   ├── linux.conf                  Linux-tailored key bindings
│   ├── mac.conf                    macOS-tailored key bindings
│   └── windows.conf                Windows terminal key bindings
│
├── tests/
│   ├── bookmark_test.c             Bookmark engine unit tests
│   ├── buffer_test.c               Buffer and row manipulation tests
│   ├── bugfixes_test.c             21 targeted bugfix regression tests
│   ├── file_test.c                 File I/O and persistence tests
│   ├── git_test.c                  Git integration test harness
│   ├── input_test.c                Input decoding and keymap tests
│   ├── phase5_integration_test.c   Full workspace integration test suite
│   ├── phase8_test.c               Multi-buffer, split panes, terminal, symbols
│   ├── phase10_test.c              Syntax highlighting & theme engine tests
│   ├── phase11_test.c              LSP services tests
│   ├── phase12_test.c              DAP, Remote VFS & templates tests
│   ├── phase13_test.c              Marketplace, SHA-256 & .cpkg tests
│   ├── phase14_test.c              Swarm intelligence tests
│   ├── phase15_test.c              Teamwork collaboration tests
│   ├── phase16_test.c              Project planning & goal tests
│   ├── phase17_test.c              Turbo Boost performance tests
│   ├── phase18_test.c              ClawOS platform convergence tests
│   ├── project_test.c              Phase 7 project tooling and diagnostics tests
│   ├── session_test.c              Session serialization and recovery tests
│   └── workspace_test.c            Workspace detection and root resolution tests
│
├── docs/
│   ├── api.md                      Plugin API and extension reference
│   ├── architecture.md             Subsystem architecture and design principles
│   ├── keymaps.md                  Keymap customization guide
│   └── roadmap.md                  Multi-phase development roadmap
│
├── .claw/
│   ├── project.conf                Active project tooling configuration
│   ├── project-output.log          Captured build and task execution output
│   └── session.claw                Serialized workspace session state
│
├── Makefile                        POSIX build system with debug, asan, and test targets
├── LICENSE                         MIT License
└── .gitignore                      Git ignore patterns
```
---

## Current Source Structure

```text
src/
├── main.c                          Application entry point and initialization
├── brackets.c                      Bracket pairing, matching, and auto-closing logic
├── indent.c                        Context-aware indentation engine and smart new-line
│
├── buffer/
│   ├── buffer.c                    Document buffer management, insert, and delete
│   ├── cursor.c                    Cursor movement, coordinate tracking, and viewport sync
│   └── row.c                       Row allocation, line splitting, joining, and indentation
│
├── command/
│   └── command.c                   Command registration, action routing, and dispatch
│
├── config/
│   └── config.c                    Multi-tier INI configuration loading and validation
│
├── editor/
│   └── editor.c                    Core editor lifecycle, event loop, and subsystem coordination
│
├── fileio/
│   └── fileio.c                    File reading, atomic writing, and Save-As workflows
│
├── git/
│   └── git.c                       Repository root discovery, status, stage, unstage, and blame
│
├── highlight/
│   └── highlight.c                 Syntax highlighting engine and keyword/token classification
│
├── history/
│   └── history.c                   Undo/Redo history engine and document state restoration
│
├── input/
│   ├── input.c                     Keyboard input processing, escape sequences, and shortcuts
│   └── rawmode.c                   POSIX terminal raw mode initialization and recovery
│
├── keymap/
│   ├── keymap.c                    Keymap profile binding registration and lookup
│   └── parser.c                    Keymap file parsing and shortcut mapping
│
├── layout/
│   └── layout.c                    Screen layout geometry, gutter calculation, and view bounds
│
├── plugin/
│   ├── plugin.c                    Plugin runtime engine, lifecycle, and event hooks
│   ├── plugin_api.c                Public C extension API implementation
│   ├── plugin_commands.c           Interactive plugin management commands
│   ├── plugin_loader.c             Dynamic shared object discovery, loading, and validation
│   └── plugin_manager.c            Plugin dashboard overlay, health checks, and statistics
│
├── render/
│   └── render.c                    Full-screen terminal rendering, overlays, and UI redraws
│
├── search/
│   └── search.c                    Interactive search engine, match highlighting, and replace
│
├── theme/
│   └── theme.c                     Color palettes, theme parser, and TrueColor/ANSI styling
│
├── ui/
│   └── statusbar.c                 Status bar rendering, diagnostic badges, and notifications
│
├── utils/
│   └── string_utils.c              String manipulation, whitespace trimming, and path utilities
│
├── viewport/
│   └── viewport.c                  Scrolling bounds, cursor tracking, and terminal resizing
│
└── workspace/
    ├── bookmark.c                  Line bookmark toggling, storage, and cyclic navigation
    ├── explorer.c                  Interactive workspace directory tree file explorer
    ├── file_switcher.c             Quick fuzzy/substring file switcher modal
    ├── project.c                   Project tooling: config discovery, task runner, diagnostics, and dashboard
    ├── recent.c                    MRU recent files tracking, history, and persistence
    ├── session.c                   Session serialization, auto-save, and state restoration
    └── workspace.c                 Workspace root detection, directory scanning, and status
```

---

## Build Instructions

### Requirements

- GCC or Clang
- GNU Make
- POSIX-compatible terminal
- Linux or macOS
- Git (required for source-control features)
- dlopen-compatible system libraries (required for runtime plugins)

### Clone Repository

```bash
git clone <repository-url>
cd claw
```

### Compile

```bash
make
```

This generates the editor executable:

```text
claw
```

### Debug Build

```bash
make debug
```

Builds Claw with debugging symbols and additional compiler diagnostics.

### Run Empty Editor

```bash
./claw
```

or

```bash
claw
```

### Open Existing File

```bash
./claw notes.txt
```

or

```bash
claw notes.txt
```

### Create New File

```bash
./claw newfile.txt
```

If the file does not exist, Claw automatically creates it when saved.

### Save Changes

```text
Ctrl + S
```

If no filename is assigned, a Save-As prompt appears:

```text
Save as: _
```

Type a filename and press Enter.

```text
Esc    Cancel Save
```

### Search

```text
Ctrl + F
```

### Navigate Search Results

```text
Ctrl + N    Next Match
Ctrl + P    Previous Match
Esc         Cancel Search
```

### Search & Replace

```text
Ctrl + R    Open Replace Prompt
Enter       Replace Current Match
Ctrl + A    Replace All Matches
Esc         Cancel Replace
```

Example:

```text
Find:    hello
Replace: world
```

### Undo / Redo

```text
Ctrl + Z    Undo
Ctrl + Y    Redo
```

### Git Integration

```text
Ctrl + G    Stage Current File
Ctrl + U    Unstage Current File
Ctrl + T    Restore Current File
Ctrl + B    Open Git Blame View
Esc         Exit Git View
```

### Plugin Manager

```text
Ctrl + K    Open Plugin Manager

↑ / ↓       Navigate Plugins
Enter       Open Plugin Details
Space       Enable / Disable Plugin
A           Toggle AutoLoad
E           Toggle Event Hooks
H           Run Health Check
R           Reload Plugins
Esc         Back / Exit
```

### Configuration Files

Default Configuration:

```text
config/default.conf
```

User Configuration:

```text
~/.config/claw/claw.conf
```

Supported settings include:

```text
tab_width
show_line_numbers
show_status_bar
show_welcome_screen
keymap
```

### Keymap Profiles

Available keymaps:

```text
default
linux
mac
windows
```

Example:

```ini
keymap=mac
```

### Syntax Highlighting

Currently Supported:

```text
C
C++
Header Files
```

Additional language support will be introduced during the Language Ecosystem phases.

### Exit Editor

```text
Ctrl + X
```

If unsaved changes exist:

```text
Press Ctrl + X twice to force quit
```

### Clean Build Files

```bash
make clean
```

### Rebuild Project

```bash
make rebuild
```

or

```bash
make clean
make
```

### Run Tests

Run the complete automated test suite across all subsystems:

```bash
make test
```

This compiles and executes all 20 standalone unit and integration suites (also verified under `make asan` / `-fsanitize=address,undefined`):
- `buffer_test` — Buffer memory allocation, row manipulation, and cursor boundaries
- `file_test` — File I/O, atomic write, Save-As workflows, and persistence
- `input_test` — Terminal keyboard decoding, escape sequences, and keymap actions
- `workspace_test` — Workspace root detection (`.claw`, `.git`), directory scanner, and configuration
- `session_test` — Session state serialization, autosave, and recovery
- `bookmark_test` — Gutter bookmark creation, deletion, and cyclic navigation
- `phase5_integration_test` — End-to-end workspace lifecycle, file switcher, and explorer
- `project_test` — Phase 7 project discovery, task runner, and compiler diagnostics parser
- `phase8_test` — Multi-buffer manager, split panes, integrated terminal, and symbol indexer
- `git_test` — Git repository dashboard, diff, log, branch, stash, and gutter markers
- `phase10_test` — Multi-language syntax highlighting and theme engine
- `phase11_test` — LSP client framing, completion, hover, definition, references, and diagnostics
- `phase12_test` — DAP debugger, Remote VFS, and project scaffolding templates
- `phase13_test` — SHA-256, HMAC-SHA256, `.cpkg` packaging, and marketplace catalogue
- `phase14_test` — Swarm intelligence registry, task dispatch, and consensus voting
- `phase15_test` — Teamwork presence, multi-cursor rendering, and chat broadcast
- `phase16_test` — Project planning goals, lifecycle transitions, and `.claw/goals.conf` persistence
- `phase17_test` — Turbo Boost dirty-row bitmask, ANSI compression, and scratch memory arena
- `phase18_test` — ClawOS hardware telemetry and self-hosting toolchain verification
- `bugfixes_test` — 21 targeted regression tests covering input CSI decoding, selection/undo, search/replace, buffer lifecycle, boost, OS, plan, and package verification

### Install Globally

```bash
sudo ln -sf "$(pwd)/claw" /usr/local/bin/claw
```

Verify installation:

```bash
which claw
```

Expected output:

```text
/usr/local/bin/claw
```

Run from anywhere:

```bash
claw
```

Open one or more files (up to 32 buffers), jump to a line, or inspect CLI flags:

```bash
claw --help          # Show usage and options (-h, --help)
claw --version       # Show Claw version (-v, --version)
claw +42 notes.txt   # Open notes.txt and jump to line 42
claw a.c b.c         # Open multiple files into separate buffers
```

### Uninstall

```bash
sudo rm /usr/local/bin/claw
```

### Troubleshooting

Rebuild from scratch:

```bash
make clean
make
```

Check compiler version:

```bash
gcc --version
```

Check installation path:

```bash
which claw
```

Verify Git availability:

```bash
git --version
```

### Current Development Status

```text
Current Phase: Phase 8 — IDE Foundation

Status: Active Development

Completed:
✓ Phase 1 — Core Editor Foundation
✓ Phase 2 — Productivity Foundation
✓ Phase 3 — Developer Platform
✓ Phase 4 — Advanced Editing Layer
✓ Phase 5 — Workspace Environment
✓ Phase 6 — Customization Platform
✓ Phase 7 — Project Tooling

In Progress:
• Multiple file buffers
• Split-screen editing
• Integrated terminal
• Workspace coordination
```

---

## Current Controls

### Navigation

```text
↑              Move Cursor Up
↓              Move Cursor Down
←              Move Cursor Left
→              Move Cursor Right
Home           Move To Start Of Line
End            Move To End Of Line
```

### Editing

```text
Printable Keys Insert Character
Enter          Create New Line
Tab            Insert Spaces (Configurable Width)
Backspace      Delete Character Left
Delete         Delete Character Right
```

### Search & Navigation

```text
Ctrl + F       Open Search Prompt
Ctrl + N       Next Match
Ctrl + P       Previous Match
Esc            Cancel Search
```

### Search & Replace

```text
Ctrl + R       Open Replace Prompt
Enter          Replace Current Match
Ctrl + A       Replace All Matches
Esc            Cancel Replace
```

### Undo & History

```text
Ctrl + Z       Undo Last Action
Ctrl + Y       Redo Last Action
```

### File Operations

```text
Ctrl + S       Save File
Ctrl + X       Quit Editor
Esc            Cancel Save-As Prompt
Ctrl + X       Confirm Quit (When Modified)
```

### Git Integration

```text
Ctrl + G       Git Add Current File
Ctrl + U       Git Unstage Current File
Ctrl + T       Git Restore Current File
Ctrl + B       Open Git Blame View
Esc            Exit Git View
```

### Project Tooling

Create `.claw/project.conf` in the workspace root:

```ini
name = claw
type = c
build = mingw32-make
run = claw
test = mingw32-make test
task.check = mingw32-make test
```

```text
Ctrl + Shift + B  Run the configured project build command
Ctrl + Shift + T  Run the configured project test task
Ctrl + Shift + O  Open the latest project output
Ctrl + Shift + D  Open project diagnostics overlay
Ctrl + Down       Select next diagnostic (status bar)
Ctrl + Up         Select previous diagnostic (status bar)
Ctrl + Shift + P  Open project dashboard
Enter             Jump to diagnostic (in diagnostics view)
Esc               Close active project overlay
```

The build command and named tasks run from the detected project root. CLAW
reports whether the command succeeded or failed in the status bar. The
`build`, `run`, and `test` fields are also available as built-in task names.
Command output is captured in `.claw/project-output.log` and can be reviewed
in the project output view. Press `Esc` to close the view.

Compiler-style diagnostics in the captured output are parsed into structured
file, line, column, severity, and message records. Use Ctrl+Shift+D to open
diagnostics, navigate with Up/Down, and press Enter to jump directly to the
diagnostic location in the code. Press Esc to close the view.

### Plugin Platform

```text
Ctrl + K       Open Plugin Manager
↑ / ↓          Navigate Plugin List
Enter          Open Plugin Details
Space          Enable / Disable Plugin
A              Toggle AutoLoad
E              Toggle Event Hooks
H              Run Health Check
R              Reload Plugins
Esc            Back / Exit Plugin Manager
```

### Plugin Details View

```text
Space          Toggle Plugin Status
A              Toggle AutoLoad
E              Toggle Event Hooks
H              Run Health Check
R              Reload Plugin
Esc            Return To Dashboard
```

### Viewport & Scrolling

```text
Auto Vertical Scrolling
Auto Horizontal Scrolling
Cursor-Aware Viewport Tracking
Dynamic Terminal Resize Support
Large File Navigation
```

### Save-As Prompt

```text
Type Filename  Enter Filename
Enter          Save File
Backspace      Delete Character
Esc            Cancel Save
```

### Search Prompt

```text
Type Query     Enter Search Text
Backspace      Delete Character
Enter          Execute Search
Esc            Cancel Search
```

### Replace Prompt

```text
Type Text      Enter Replacement
Enter          Replace Current Match
Ctrl + A       Replace All Matches
Backspace      Delete Character
Esc            Cancel Replace
```

### Git View

```text
↑ / ↓          Navigate Blame Output
Esc            Return To Editor
```

### Status Information

```text
Filename       Current Open File
Modified       Unsaved Changes Indicator
Language       Active Syntax Language
Branch         Current Git Branch
Lines          Total Line Count
Ln             Current Line Number
Col            Current Column Number
Search Info    Match Statistics
Plugin Info    Plugin Status Updates
Git Info       Repository Status
```

### Configuration Controls

```text
Config File      ~/.config/claw/claw.conf
Keymaps          Linux / macOS / Windows
Tab Width        Configurable (1–16)
Line Numbers     Toggleable
Status Bar       Toggleable
Welcome Screen   Toggleable
```

### Plugin Dashboard Statistics

```text
Loaded Plugins     Total Runtime Plugins
Enabled Plugins    Active Plugins
Disabled Plugins   Inactive Plugins
Health Score       Plugin Health Status
Command Runs       Plugin Command Statistics
Event Hooks        Startup/Save/Search/Exit Hooks
```

### Supported Views

```text
Editor View        Primary Editing Workspace
File Explorer      Workspace Directory Browser
Quick Switcher     Interactive Recent & Project File Search
Git Blame View     Repository Line History
Plugin Dashboard   Plugin Overview
Plugin Details     Plugin Information & Controls
Search Mode        Search Interface
Replace Mode       Search & Replace Interface
Go-to-Line Mode    Line & Column Jumping Interface
Save-As Mode       Filename Entry Interface
```

### Workspace & Navigation Controls (Phase 5)

```text
Alt + E       Open Workspace File Explorer
Alt + Q       Open Quick File Switcher
Alt + G       Go to Line Prompt (line or line:col)
Alt + B       Toggle Line Bookmark
Alt + ↓       Jump to Next Bookmark (Cyclic)
Alt + ↑       Jump to Previous Bookmark (Cyclic)
Alt + C       Clear All Bookmarks
Alt + W       Workspace Status & Root Refresh
Alt + S       Save Current Session State
Alt + R       Restore Last Session State
```

### Workspace File Explorer

```text
↑ / ↓          Navigate Directory Entries
Enter          Open Selected File / Enter Subdirectory
Backspace / ←  Navigate to Parent Directory
Esc            Close File Explorer & Return to Editor
```

### Quick File Switcher

```text
Type Filter    Substring Filter Candidates in Real Time
↑ / ↓          Navigate Matched File List
Enter          Open Selected File Instantly
Backspace      Delete Character from Query
Esc            Cancel Switcher
```

### Go-To-Line Prompt

```text
Type Line      Enter Line Number or line:col (e.g., 42 or 42:10)
Enter          Execute Jump & Center Viewport
Backspace      Delete Character
Esc            Cancel Jump
```

### IDE Foundation Controls (Phase 8)

```text
Ctrl + W               Close Active Buffer / Pane
Ctrl + Tab             Cycle to Next Open Buffer
Ctrl + Shift + Tab     Cycle to Previous Buffer
Ctrl + \               Split Viewport Vertically
Ctrl + -               Split Viewport Horizontally
Alt + O                Switch Active Pane
Ctrl + `               Toggle Integrated Terminal Drawer
Ctrl + Shift + S       Symbol Search & Structure Indexer
Ctrl + [1-9]           Direct Jump to Buffer N
```

### Source Control Platform Controls (Phase 9)

```text
Ctrl + Shift + G / Alt + 5  Open Source Control Dashboard
Ctrl + Shift + K            Open Git Diff Viewer
Ctrl + Shift + L            Open Git Log History & Commit Details
Ctrl + Shift + C            Open Git Commit Dialog Modal
Ctrl + Shift + R            Open Git Branch Management Modal
Ctrl + Shift + Z            Open Git Stash Management Modal
Ctrl + G                    Stage Current File (git add)
Ctrl + T                    Restore Current File (git restore)
Ctrl + U                    Unstage Current File (git restore --staged)
Ctrl + B                    Git Blame Inspector View
```

#### Source Control Dashboard Shortcuts

```text
[s] Stage/Unstage File       [S] Stage All Files
[U] Unstage All Files        [c] Open Commit Dialog
[d] View Diff for File       [l] View Git Log History
[b] Branch Management        [z] Stash Management
[Enter] Open File in Editor  [Tab / Left / Right] Cycle Section
[r] Refresh Repository       [q / Esc] Exit Dashboard
```

---

## Architecture

```text
┌─────────────────────────────────────────────────────────────┐
│                         Terminal UI                         │
│                   Keyboard • Views • Prompts               │
└─────────────────────────────┬───────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                    Input & Command Layer                    │
│                                                             │
│  Input Engine • Keymaps • Commands • Event Routing          │
└─────────────────────────────┬───────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                       Editor Core Layer                     │
│                                                             │
│  Buffer • Rows • Cursor • History • Search • Editing        │
└─────────────────────────────┬───────────────────────────────┘
                              │
          ┌───────────────────┼───────────────────┐
          │                   │                   │
          ▼                   ▼                   ▼
┌─────────────────┐ ┌─────────────────┐ ┌─────────────────┐
│ File System     │ │ Render Engine   │ │ Config & Theme  │
│                 │ │                 │ │                 │
│ File I/O        │ │ Viewport        │ │ Settings        │
│ Persistence     │ │ Status Bar      │ │ Themes & Layout │
│ Document State  │ │ Syntax Engine   │ │ Profiles & Style│
└────────┬────────┘ └────────┬────────┘ └────────┬────────┘
         │                   │                   │
         └──────────┬────────┴──────────┬────────┘
                    │                   │
                    ▼                   ▼
┌─────────────────────────┐ ┌─────────────────────────┐
│   Source Control Layer  │ │    Extension Layer      │
│                         │ │                         │
│ Git Integration         │ │ Plugin Runtime          │
│ Repository Awareness    │ │ Plugin Manager          │
│ Status Tracking         │ │ Plugin API             │
│ Blame / Diff Systems    │ │ Event Hooks            │
└─────────────┬───────────┘ └─────────────┬───────────┘
              │                           │
              └─────────────┬─────────────┘
                            │
                            ▼
┌─────────────────────────────────────────────────────────────┐
│             Workspace & Project Tooling Layer               │
│                                                             │
│ Workspaces • Projects • Tasks • Diagnostics • Sessions      │
└─────────────────────────────┬───────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                     IDE Foundation Layer                    │
│                                                             │
│ Multiple Buffers • Split Views • Terminal Integration      │
└─────────────────────────────┬───────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                    Language Ecosystem Layer                 │
│                                                             │
│ Syntax Packages • Language Definitions • Toolchains        │
└─────────────────────────────┬───────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                 Intelligent Development Layer               │
│                                                             │
│ LSP • Diagnostics • Completion • Navigation • Refactoring  │
└─────────────────────────────┬───────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                  Advanced Platform Services                 │
│                                                             │
│ Remote Development • Workspace Services • Automation       │
└─────────────────────────────┬───────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                       Claw Ecosystem                        │
│                                                             │
│ Marketplace • Community Plugins • Extensions • Services    │
└─────────────────────────────────────────────────────────────┘
```

## Architectural Principles

```text
- Layered architecture with clear subsystem boundaries
- Modular component design
- Separation of editor core and platform services
- Extensibility through plugins and public APIs
- Workspace-oriented development workflows
- Terminal-first user experience
- Performance-focused implementation
- Incremental phase-driven development
- Cross-platform POSIX compatibility
- Long-term maintainability and scalability
```

## Component Responsibilities

### Core Editor Foundation

#### Editor Core

- Application startup and shutdown
- Global editor state management
- Event loop execution
- Subsystem coordination
- Mode switching and workflow management
- Runtime service orchestration
- Editor lifecycle control
- Platform integration management

#### Input & Interaction Layer

- Raw terminal processing
- Keyboard event handling
- Escape sequence decoding
- Shortcut processing
- Modifier key detection
- Input normalization
- Cross-platform keyboard compatibility
- User interaction routing

#### Command Framework

- Command registration
- Command dispatching
- Action execution
- Context-aware command routing
- Command abstraction layer
- Editor workflow integration
- Extensible command architecture
- Future plugin command integration

#### Configuration Platform

- Configuration management
- User preference loading
- Runtime settings access
- Configuration validation
- Profile management
- Environment customization
- Keymap integration
- User experience personalization

#### Rendering Engine

- Screen rendering
- ANSI terminal output
- Incremental redraw logic
- Cursor rendering
- Highlight rendering
- Search result rendering
- View rendering
- UI state presentation
- Performance optimization

#### Syntax Platform

- Language detection
- Syntax highlighting
- Keyword recognition
- Token classification
- Theme integration foundation
- Highlight caching
- Language definition management
- Future language package support

#### Viewport Engine

- Vertical scrolling
- Horizontal scrolling
- Cursor tracking
- Screen calculations
- Window resize handling
- Large file navigation
- Rendering optimization
- Future split-view support

#### Status System

- Editor status reporting
- File information display
- Position tracking
- Search feedback
- Plugin feedback
- Git feedback
- Runtime notifications
- User messaging

#### File System Platform

- File loading
- File saving
- Save-As workflows
- Filename management
- Document persistence
- Change tracking
- File metadata management
- Future workspace persistence

---

### Productivity Foundation

#### Buffer Engine

- Document storage
- Row management
- Character insertion
- Character deletion
- Line insertion
- Line removal
- Line splitting
- Line merging
- Dynamic memory allocation
- Document state tracking

#### Cursor Engine

- Cursor movement
- Position tracking
- Navigation logic
- Screen position mapping
- Viewport interaction
- Selection foundation
- Editing workflow integration

#### Search Platform

- Text search
- Match discovery
- Match navigation
- Match statistics
- Search highlighting
- Search result tracking
- Replace operations
- Future project-wide search support

#### History System

- Undo operations
- Redo operations
- Edit tracking
- Action recording
- History management
- Recovery operations
- Multi-line action support
- Future persistent history support

---

### Developer Platform

#### Plugin Runtime

- Dynamic plugin loading
- Plugin discovery
- Plugin registration
- Runtime management
- Plugin lifecycle control
- Plugin validation
- Plugin statistics
- Plugin monitoring

#### Plugin API

- Extension interfaces
- Command registration
- Event registration
- Editor integration
- Runtime communication
- Third-party extension support
- Plugin compatibility layer
- Future marketplace integration

#### Plugin Management System

- Plugin dashboard
- Plugin monitoring
- Plugin configuration
- Plugin health checks
- Runtime reload support
- AutoLoad management
- Event hook management
- Plugin diagnostics

---

### Advanced Editing Layer

#### Advanced Editing System

- Smart indentation
- Indentation-aware editing
- Bracket intelligence
- Auto-closing delimiters
- Smart backspace handling
- Smart tab processing
- Duplicate line operations
- Line movement operations
- Comment workflows
- Editing productivity automation

---

### Source Control Platform

#### Git Integration

- Repository detection
- Repository awareness
- Branch tracking
- Status monitoring
- File state analysis
- Git operations
- Blame integration
- Repository metadata management

#### Git Workspace Services

- Git dashboard
- Blame viewer
- Repository reporting
- Change visualization
- Workflow feedback
- Source-control integration
- Future diff viewer support
- Future history explorer support

---

### Workspace Environment

#### Workspace Services

- Session management
- Project awareness
- Workspace tracking
- File navigation foundation
- Environment state management
- Project organization support
- Future explorer integration
- Future workspace automation

---

### Customization Platform

#### Personalization Services

- Theme management
- Appearance customization
- Editor profiles
- Layout preferences
- User-defined workflows
- Shortcut customization
- Visual customization
- Environment personalization

---

### Project Tooling

#### Project Configuration & Discovery
- Workspace-level .claw/project.conf discovery
- Project metadata models (name, type, root path, config path)
- Key-value configuration parsing with whitespace and comment trimming
- Protected state transitions and fallback handling

#### Task Execution & Build Integration
- Root-anchored command execution for build, run, and test
- Named task execution model (task.<name> = <command>)
- Output capture to .claw/project-output.log with stderr redirection
- Exit code normalization and status bar notifications

#### Compiler Diagnostics & Navigation
- Compiler diagnostic line parsing (errors, warnings, notes, fatal errors)
- Line and column offset extraction supporting Windows and POSIX paths
- Interactive diagnostics navigation overlay with dynamic scrolling
- Enter-to-jump direct file navigation and cursor positioning
- Status bar diagnostic cycling (Ctrl+Down / Ctrl+Up)

#### Project Dashboard & Monitoring
- Centralized project status dashboard (Ctrl+Shift+P)
- Project metadata, task inventory, and diagnostic counts
- Full captured output inspection panel (Ctrl+Shift+O)

---

### IDE Foundation

#### IDE Services

- Multi-buffer architecture
- Split views
- Workspace coordination
- Terminal integration
- Navigation systems
- Development workflows
- Project-centric editing
- IDE infrastructure

---

### Language Ecosystem

#### Language Services

- Language definitions
- Syntax packages
- Parser integrations
- Toolchain integration
- Language-specific workflows
- Ecosystem management
- Language extensibility
- Cross-language support

---

### Intelligent IDE Services

#### Intelligence Layer

- LSP integration
- Code completion
- Diagnostics
- Symbol navigation
- Refactoring support
- Intelligent analysis
- Development assistance
- Productivity services

---

### Advanced Platform Services

#### Platform Infrastructure

- Remote development
- Workspace synchronization
- Automation services
- Platform APIs
- Service integrations
- Distributed workflows
- Advanced tooling
- Infrastructure management

---

### Claw Ecosystem

#### Ecosystem Services

- Plugin marketplace
- Community extensions
- Package distribution
- Extension discovery
- Ecosystem management
- Developer tooling
- Community infrastructure
- Long-term platform growth

---

## Development Roadmap

### Phase 1 — Core Editor Foundation

**Status:** Complete

- Project architecture and modular source layout
- Editor lifecycle and event loop
- Terminal raw mode support
- Keyboard input processing
- Cursor navigation system
- Dynamic text buffer engine
- Multi-line editing support
- File loading and saving
- Viewport and scrolling engine
- Search platform
- Undo / Redo history system
- Configuration management
- Keymap architecture
- Syntax highlighting framework
- Search & Replace workflows
- Save-As workflow

---

### Phase 2 — Productivity Foundation

**Status:** Complete

- Search and navigation workflows
- Search & Replace operations
- Undo / Redo system
- Edit history management
- Configuration platform
- Keymap customization
- Command framework
- Editing productivity workflows
- User workflow optimization
- Productivity-focused editing foundation

---

### Phase 3 — Developer Platform

**Status:** Complete

- Runtime plugin loading
- Dynamic module support
- Plugin API
- Event hook architecture
- Custom command registration
- Plugin Manager
- Plugin Dashboard
- Plugin Details View
- Plugin enable / disable controls
- AutoLoad configuration
- Event Hook configuration
- Plugin reload system
- Plugin health monitoring
- Plugin statistics tracking
- Third-party extension support

---

### Phase 4 — Advanced Editing Layer

**Status:** Completed

- Smart indentation engine
- Indentation-aware new line creation
- Auto-closing brackets
- Bracket matching and visual highlighting
- Jump-to-bracket navigation (`Alt+]`)
- Word-based navigation (`Ctrl+←` / `Ctrl+→`)
- Line boundary navigation (`Home` / `End`)
- Smart tab and unindent handling (`Tab` / `Shift-Tab`)
- Smart backspace handling
- Duplicate line operations (`Alt+D`)
- Move line up/down (`Shift+↑` / `Shift+↓`)
- Comment / Uncomment support (`Alt+/`)
- Line join operations (`Alt+J`)
- Line split operations
- Editing productivity commands
- Advanced cursor workflows
- Editing automation framework

---

### Phase 5 — Workspace Environment

**Status:** Completed

- Session management & state restoration
- Workspace tracking & dynamic root detection
- Recent files & workspace history (MRU)
- Project navigation & Go-To-Line workflows
- Built-in workspace file explorer
- Workspace persistence & auto-save
- Quick file switching modal
- Full bookmark system with gutter indicator & cyclic jumping
- Workspace configuration files (.claw/workspace.conf)

---

### Phase 6 — Customization Platform

**Status:** Complete

- Theme engine
- Color schemes
- User-defined themes
- Appearance profiles
- Layout customization
- Status bar customization
- User personalization workflows
- Theme package support

---

### Phase 7 — Project Tooling

**Status:** Complete

- Project configuration discovery from .claw/project.conf
- Project metadata and configuration model
- Build command execution (Ctrl+Shift+B)
- Named project task runner (Ctrl+Shift+T)
- Captured build and task output panel (Ctrl+Shift+O)
- Compiler diagnostics parser (error, warning, note, fatal error)
- Diagnostics navigation overlay and jump-to-location (Ctrl+Shift+D, Enter)
- Quick status-bar diagnostic cycling (Ctrl+Down / Ctrl+Up)
- Project dashboard overlay (Ctrl+Shift+P)
- Tooling state management and reset protection

---

### Phase 8 — IDE Foundation

**Status:** Complete

- Multiple file buffers and switcher
- Split views (horizontal & vertical)
- Integrated terminal environment
- Workspace coordination
- Symbol search and structure indexer
- Advanced navigation systems
- IDE infrastructure layer

---

### Phase 9 — Source Control Platform

**Status:** Complete

- Interactive Git diff viewer with syntax color formatting
- Working tree vs staged index diff toggle
- Interactive Git log viewer with commit list and details/patch inspector
- Interactive commit workflow modal with staging integration
- Branch management modal (list, create, checkout, delete)
- Git stash support (list, pop, apply, drop, save)
- Real-time inline change / diff indicators in gutter (+, ~, _)
- Centralized repository dashboard / overview panel
- Full keyboard integration and command dispatching
- Automated test suite with zero memory leaks (ASan/UBSan verified)

---

### Phase 10 — Language Ecosystem

**Status:** Complete

- Python support
- Java support
- JavaScript support
- TypeScript support
- Rust support
- Go support
- Markdown support
- JSON support
- Language package architecture

---

### Phase 11 — Intelligent IDE Services

**Status:** Complete

- Language Server Protocol (LSP)
- Code completion
- Diagnostics
- Symbol navigation
- Refactoring tools
- Intelligent code analysis
- Development assistance services

---

### Phase 12 — Advanced Platform Services

**Status:** Complete

- Remote development
- Workspace synchronization
- Automation services
- Platform integrations
- Distributed development workflows
- Advanced developer tooling

---

### Phase 13 — Claw Ecosystem

**Status:** Complete

- Plugin marketplace
- Community extensions
- Extension discovery platform
- Package distribution system
- Developer ecosystem
- Collaborative development features
- AI-assisted workflows
- Modern terminal-first development platform

---

### Phase 14 — Swarm Intelligence Engine (`/swarm`)

**Status:** Complete

- Multi-agent specialist registry
- Autonomous task dispatching
- Code proposal diff generation
- Consensus voting and threshold validation
- Interactive Swarm Dashboard modal

---

### Phase 15 — Real-Time Teamwork & Collaboration (`/teamwork`)

**Status:** Complete

- Peer presence and room session protocol
- Multi-cursor viewport rendering with ANSI user badges
- Team broadcast messaging and real-time chat
- Shared workspace state synchronization

---

### Phase 16 — Project Planning & Goal Management (`/plan`, `/goal`)

**Status:** Complete

- Structured goal and milestone tracker
- Cyclical status progression (TODO -> IN_PROGRESS -> REVIEW -> DONE)
- Progress metrics, velocity calculations, and atomic persistence
- Interactive Plan and Goal Dashboard modal

---

### Phase 17 — Turbo Boost Performance Engine (`/boost`)

**Status:** Complete

- Dirty-row bitmask skip cache
- Redundant ANSI sequence compaction
- Zero-allocation 64KB scratch memory arena
- Performance telemetry HUD (FPS, latency, cache hits)

---

### Phase 18 — Operating System Platform Convergence (ClawOS)

**Status:** Complete

- System hardware and kernel telemetry
- Toolchain self-hosting verification (compiler, make, git)
- ClawOS bootstrap environment and standalone developer platform
- Unified 18-phase platform convergence

---

## Implemented Features

### Phase 1 — Core Editor Foundation

#### Editor Core

- Modular editor architecture
- Central editor lifecycle management
- Main event loop
- Application startup and shutdown workflows
- Terminal-first editing environment
- POSIX-compliant implementation
- GCC and Clang compatibility
- Portable build system

#### Input System

- Raw terminal mode
- Real-time keyboard input processing
- Escape sequence decoding
- Arrow key navigation
- Control-key shortcuts
- Alt-key support
- Safe terminal restoration
- Terminal state recovery

#### Buffer Engine

- Dynamic text buffer
- Row-based document model
- Character insertion and deletion
- Forward deletion support
- Dynamic row allocation and removal
- Automatic buffer growth
- Efficient memory management
- Document modification tracking

#### Cursor System

- Horizontal and vertical navigation
- Boundary-aware movement
- Position tracking
- Column preservation
- Cursor correction logic
- Viewport-aware positioning

#### Multi-Line Editing

- New line creation
- Line splitting and merging
- Multi-line navigation
- Dynamic row management
- Cursor-aware line operations

#### File System

- Open existing files
- Create new files
- Save files
- Save-As workflow
- Filename tracking
- Persistent storage
- Unsaved change detection
- Exit confirmation protection
- Automatic syntax re-detection

#### Viewport Engine

- Vertical scrolling
- Horizontal scrolling
- Dynamic viewport updates
- Cursor-aware viewport tracking
- Large-file navigation
- Terminal resize adaptation
- Screen position calculations

#### Rendering Engine

- Full-screen rendering
- Real-time screen refresh
- Cursor rendering
- Line number rendering
- Search highlighting rendering
- Syntax highlighting rendering
- Welcome screen rendering
- Status bar rendering
- ANSI terminal output

#### User Interface

- Welcome screen
- Status bar
- Search prompt
- Replace prompt
- Save-As prompt
- Context-aware status messages
- File information display
- Cursor position display
- Modification indicators

#### Syntax Platform

- C syntax highlighting
- Header file highlighting
- Keyword highlighting
- Type highlighting
- Number highlighting
- String highlighting
- Character highlighting
- Operator highlighting
- Single-line comments
- Multi-line comments
- Preprocessor directives
- Language detection
- Highlight caching
- ANSI color rendering

---

### Phase 2 — Productivity Foundation

#### Search & Navigation

- Search prompt
- Match discovery
- Match highlighting
- Current match tracking
- Match counting
- Search statistics
- Next-match navigation
- Previous-match navigation
- Search cancellation

#### Search & Replace

- Replace current match
- Replace all matches
- Match tracking
- Replacement statistics
- Automatic next-match navigation
- Document-wide replacement

#### History System

- Undo support
- Redo support
- Edit history tracking
- Multi-line history support
- Action recording
- Undo stack management
- Redo stack management
- History state control

#### Configuration Platform

- INI-style configuration parser
- User configuration support
- XDG configuration support
- Layered configuration loading
- Runtime settings access
- Configurable tab width
- Toggleable line numbers
- Toggleable status bar
- Toggleable welcome screen

#### Keymap Platform

- Custom key bindings
- Multiple keymap profiles
- Keymap file support
- Keyboard layout abstraction
- Command lookup engine
- Shortcut customization

#### Command Framework

- Command dispatch architecture
- Centralized action routing
- Keymap integration
- Editor action execution
- Extensible command system

---

### Phase 3 — Developer Platform

#### Plugin Runtime

- Runtime plugin loading
- Dynamic module support
- Plugin discovery
- Plugin registration
- Plugin lifecycle management
- Plugin API
- Third-party plugin support

#### Event System

- Startup hooks
- Save hooks
- Search hooks
- Exit hooks
- Event dispatch integration

#### Plugin Management

- Interactive Plugin Dashboard
- Plugin Details View
- Plugin enable / disable controls
- Runtime plugin reloading
- Plugin health monitoring
- Plugin statistics tracking
- Plugin state management

#### Plugin Controls

- Runtime plugin toggling
- AutoLoad configuration
- Event Hook configuration
- Plugin reload controls
- Plugin health checks
- Dashboard status reporting

#### Included Plugins

- Hello Plugin
- Statistics Plugin
- Format Plugin

#### Git Integration

- Git repository detection
- Repository root discovery
- Branch tracking
- Git status parsing
- Modified file detection
- Staged file detection
- Untracked file detection
- Git Add integration
- Git Restore integration
- Git Unstage integration
- Repository metadata refresh

#### Git Workspace Features

- Git Blame viewer
- Read-only Git view
- Temporary blame-file generation
- Repository-aware workflows
- Git operation feedback
- Return-to-editor workflow

---

### Phase 4 — Advanced Editing Layer

#### Completed

- Auto indentation and smart indentation engine
- Indentation-aware new line creation
- Auto-closing brackets and delimiter skip logic
- Bracket matching and visual highlighting
- Smart backspace handling (indentation zone aware)
- Smart tab and unindent behavior (`Tab` / `Shift-Tab`)
- Duplicate line operations (`Alt+D`)
- Move line up/down (`Shift+↑` / `Shift+↓`)
- Comment / Uncomment support (`Alt+/`)
- Line join operations (`Alt+J`) and line split
- Word-based navigation (`Ctrl+←` / `Ctrl+→`)
- Line boundary navigation (`Home` / `End`)
- Jump to matching delimiter (`Alt+]`)

---

### Phase 5 — Workspace Environment

#### Completed

- Dynamic workspace root detection (`.claw`, `.git`, or working directory)
- Workspace configuration files (`.claw/workspace.conf` with cascading overrides)
- Recent files & workspace history tracker (MRU ordering & persistence)
- Editor session serialization & automatic restoration (`session.claw`)
- Go-to-line navigation workflow (`Alt+G` / `:line`)
- Comprehensive bookmark system with gutter indicator & cyclic jumping (`Alt+B`, `Alt+Down`, `Alt+Up`, `Alt+C`)
- Interactive Quick File Switcher modal (`Alt+Q`)
- Built-in Workspace File Explorer dashboard (`Alt+E`)
- Status bar workspace branding & active bookmark indicators

---

### Phase 6 — Customization Platform

#### Completed

- Theme engine and color scheme definitions
- TrueColor 24-bit and 256-color terminal palette support
- Custom user theme loading from `~/.config/claw/themes/`
- Status bar layout and segment customization
- User appearance profiles and runtime switching
- Customizable line numbers, gutter dimensions, and cursor styles

---

### Phase 7 — Project Tooling

#### Completed

- Project configuration discovery (`.claw/project.conf`)
- Project metadata models and safe state initialization
- Build command integration (`Ctrl+Shift+B` / `project_build`)
- Project test task runner (`Ctrl+Shift+T` / `project_test`)
- Arbitrary named task execution (`task.<name> = <command>`)
- Output capture and stderr redirection to `.claw/project-output.log`
- Scrollable captured output view overlay (`Ctrl+Shift+O` / `project_output`)
- Compiler diagnostics parser for `error`, `warning`, `note`, and `fatal error`
- Line and column offset extraction with cross-platform path handling
- Interactive diagnostics navigation overlay with dynamic viewport scrolling (`Ctrl+Shift+D`)
- Direct code jump to diagnostic location on `Enter`
- Quick status-bar diagnostic cycling (`Ctrl+Down` / `Ctrl+Up`)
- Comprehensive project dashboard (`Ctrl+Shift+P`) with tasks, output, and diagnostic breakdown
- Tooling state reset and automatic reload on workspace switch (`Alt+W`)

---

### Phase 8 — IDE Foundation

#### Completed

- Multi-buffer management engine (`include/buffer_manager.h`, `src/buffer/buffer_manager.c`) supporting up to 64 concurrent open buffers
- Fast buffer switching (`Ctrl+Tab` / `Ctrl+Shift+Tab`) with MRU ordering and numeric buffer selection (`Ctrl+1` through `Ctrl+9`)
- Safe buffer closure (`Ctrl+W`) with dirty checking, buffer eviction, and automatic active pane buffer re-assignment
- Split-screen pane layout engine (`include/split.h`, `src/layout/split.c`) with vertical (`Ctrl+\`) and horizontal (`Ctrl+-`) splits
- Dynamic viewport sizing, independent cursors, and active pane switching (`Alt+O`)
- Integrated bottom terminal drawer (`include/terminal.h`, `src/terminal/terminal.c`) with pseudo-terminal (`forkpty`) subshell execution
- Interactive terminal drawer toggle (`Ctrl+\``), real-time ANSI terminal rendering, and scrollback support
- Fast workspace symbol indexer (`include/symbols.h`, `src/workspace/symbols.c`) parsing C functions, structs, enums, unions, macros, and typedefs
- Interactive symbol search overlay (`Ctrl+Shift+S`) with incremental filtering and direct jump-to-definition

---

### Phase 9 — Source Control Platform

#### Completed

- Interactive Git Repository Dashboard (`Ctrl+Shift+G` / `Alt+5`) with unified view of staged, unstaged, and untracked files
- Dual-state (`MM`, `AM`, `MD`) file tracking in status engine (`gitRefreshRepo`) ensuring concurrent index and worktree modifications are properly represented
- Inline file operations in Git Dashboard: stage (`s`), unstage (`u`), discard modifications / delete untracked (`x`), commit (`c`), and refresh (`r`)
- Interactive Git Diff Viewer (`Ctrl+Shift+K`) with syntax-highlighted unified diffs, hunk jumping (`n` / `p`), and instant staging toggle (`s`)
- Repository Commit History Log viewer (`Ctrl+Shift+L`) displaying commit SHAs, authors, dates, and commit messages with expandable patch inspection
- Safe Git Commit Dialog (`Ctrl+Shift+C`) with non-whitespace validation, temporary message file handling (`CLAW_COMMIT_MSG`), and atomic commit invocation
- Branch Management Modal (`Ctrl+Shift+R`) with branch creation, strict git-ref character validation (`~`, `^`, `:`, `?`, `*`, `[`, `\`, `@`), switching, and safe branch deletion with index clamping
- Stash Management Modal (`Ctrl+Shift+Z`) supporting stash push with custom messages, stash list inspection, pop, and drop operations
- Real-time inline gutter change indicators (`+` added, `~` modified, `_` deleted) derived from `git diff -U0` with top-of-file deletion support (`newStart == 0`)
- Multi-pane gutter status isolation guarding split-screen views so only matching file buffers display git gutter indicators
- Robust POSIX single-quote shell escaping (`gitEscapeShellArg`) and porcelain unquoting (`gitUnescapePath`) preventing command injection and shell syntax breakages
- Submodule and worktree `HEAD` resolution parsing `gitdir:` directives and direct commit SHA extraction for detached `HEAD` states
- Clean editor shutdown hooks guaranteeing all Git modals and resources are freed without memory leaks

---

### Phase 10 — Language Ecosystem

#### Completed

- Multi-language lexical syntax highlighting engine supporting C, Python, JavaScript, TypeScript, Rust, Go, Markdown, HTML, and JSON
- Language definitions with keyword registries, preprocessor tokens, and string/comment delimiter matchers
- Per-row highlight token caching (`Row.hl`) with multi-line comment and string state tracking (`Row.hlOpenState`)
- Language-aware smart indentation and single-line / block comment toggling

---

### Phase 11 — Intelligent IDE Services (LSP)

#### Completed

- Language Server Protocol (LSP) JSON-RPC client and transport abstraction
- Context-aware code completion popup (`Ctrl+Space`) triggered at cursor location
- Direct symbol definition resolution (`Ctrl+]`) opening target files and jumping to line/col
- Interactive hover documentation popup (`Alt+K`) rendering type signatures and docstrings
- Cross-project reference locator (`Alt+Shift+F`) gathering symbol usages into a jump list
- Code actions & quick-fix modal (`Alt+Enter`)
- Real-time compiler diagnostics with gutter error (`E`) and warning (`W`) severity markers

---

### Phase 12 — Advanced Platform Services (DAP, Remote, Templates)

#### Completed

- Debug Adapter Protocol (DAP) client engine with breakpoint toggling (`F9`), launch/continue (`F5`), stop (`Shift+F5`), pause (`F6`), step-over (`F10`), step-into (`F11`), and step-out (`Shift+F11`)
- Visual breakpoint indicator (`B`) and execution pointer (`>`) in editor line gutter
- Comprehensive DAP debugger dashboard (`Alt+V`) displaying call stack frames and local variables
- Remote Virtual File System (`Ctrl+Shift+U`) supporting SSH and HTTPS remote file fetching, local caching, and remote saving
- Interactive Project Scaffolding Wizard (`Alt+N`) generating complete project trees for C, Rust, Go, Python, and Web

---

### Phase 13 — Claw Ecosystem (.cpkg & Marketplace)

#### Completed

- Digitally signed extension archive format (.cpkg) with binary magic header, manifest JSON length, and payload
- Cryptographic SHA-256 hash calculation engine and HMAC-SHA256 digital signature validation
- Package manifest parser and integrity verification preventing tampered extension installation
- Interactive Marketplace Modal (`Ctrl+Shift+M`) with search filtering, category tabs (Themes, Languages, Tools, LSP, Productivity), install, upgrade, and uninstall workflows

---

### Phase 14 — Swarm Intelligence Engine (`/swarm`)

#### Completed

- Autonomous multi-agent coordination protocol with agent specialist registry (Reviewer, Refactor, Security, Tester, Architect)
- Dynamic task creation, file/line targeting, and autonomous dispatching to idle swarm agents
- Automated code proposal diff generation with confidence scoring (0–100%)
- Multi-agent consensus voting engine with approval thresholds and merge application
- Interactive Swarm Intelligence Dashboard modal (`Alt+Shift+W`) for real-time monitoring and task dispatching

---

### Phase 15 — Real-Time Teamwork & Collaboration (`/teamwork`)

#### Completed

- Real-time collaborative shared session protocol (`teamworkConnect`, `teamworkDisconnect`)
- Peer presence registry tracking connected collaborators, active files, and live `(x, y)` cursor coordinates
- Viewport multi-cursor rendering displaying remote peer cursors with distinct ANSI color badges directly inside document rows
- In-editor broadcast chat channel (`Alt+Shift+C`) with timestamps and sender attribution

---

### Phase 16 — Project Planning & Goal Management (`/plan`, `/goal`)

#### Completed

- Structured project goal model with unique IDs (`GOAL-01`), categories (Core, Feature, Bugfix, Perf, Security), and priority levels (Low, Med, High, Critical)
- Cyclical status progression (`TODO` -> `IN_PROGRESS` -> `REVIEW` -> `DONE`) with progress bar calculations
- Atomic persistence to `.claw/goals.conf` and real-time status bar summary metrics
- Interactive Plan and Goal Dashboard modal (`Alt+Shift+P`) with category filtering (`Tab`), status cycling (`Space`), and progress adjustment (`+`/`-`)

---

### Phase 17 — Turbo Boost Performance Engine (`/boost`)

#### Completed

- Dirty-row bitmask skip cache (`dirtyBitmap`) eliminating redundant screen rendering on clean lines
- Redundant ANSI sequence compactor eliminating duplicate adjacent color escape sequences
- Pre-allocated 64KB aligned fast scratch memory arena (`boostArenaAlloc`) eliminating heap malloc calls during rendering
- Performance Telemetry HUD (`Alt+Shift+T`) displaying real-time FPS, frame latency in microseconds, dirty rows skipped, and bytes compressed

---

### Phase 18 — Operating System Platform Convergence (ClawOS)

#### Completed

- Native hardware and kernel diagnostics discovering CPU cores, architecture (`x86_64`/`aarch64`), and system RAM metrics
- Toolchain self-hosting verification confirming local compiler (`gcc`/`clang`), `make`, and `git` availability
- Platform convergence integrating all 18 evolutionary subsystems into a unified developer OS foundation
- ClawOS Platform Overview Dashboard modal (`Alt+Shift+O`)

---

## Keymaps Reference

### Core Editing

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Ctrl+S` | `save` | Save active file buffer to disk |
| `Ctrl+X` | `quit` | Exit Claw editor (prompts if unsaved changes exist) |
| `Ctrl+Z` | `undo` | Undo last editing action |
| `Ctrl+Y` | `redo` | Redo previously undone action |
| `Ctrl+F` | `search` | Find text in active buffer |
| `Ctrl+R` | `replace` | Search and replace text interactively |
| `Ctrl+A` | `replace_all` | Search and replace all occurrences |
| `Ctrl+N` | `next_match` | Jump to next search match |
| `Ctrl+P` | `prev_match` | Jump to previous search match |
| `Alt+D` | `duplicate_line` | Duplicate current line |
| `Alt+Shift+Up` | `move_line_up` | Move current line up |
| `Alt+Shift+Down` | `move_line_down` | Move current line down |
| `Shift+Arrows` / `Shift+Home` / `Shift+End` | — | Extend text selection (single-line and multi-line) |
| `Ctrl+A` (in Editor) | — | Select all text in active buffer |
| `Alt+/` | `comment_line` | Toggle line comment (`//` / `#` / `<!-- -->`) |
| `Alt+J` | `join_lines` | Join current line with next line |
| `Tab` | `indent` | Insert indentation or indent selected block |
| `Shift+Tab` / `BackTab` | `unindent` | Unindent current line or selected block |
| `Alt+]` | `goto_bracket` | Jump to matching delimiter bracket `()`, `[]`, `{}` |
| `Ctrl+Left` | `word_left` | Navigate cursor one word to the left |
| `Ctrl+Right` | `word_right` | Navigate cursor one word to the right |
| `Home` | `home` | Jump to line start (column 0) |
| `End` | `end` | Jump to end of current line |
| `PageUp` / `PageDown` | `page_up` / `page_down` | Scroll cursor one viewport page up / down |
| `Ctrl+Home` / `Ctrl+End` | `file_start` / `file_end` | Jump to beginning / end of file |

### Workspace & Navigation (Phase 5)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Alt+G` | `goto_line` | Go to line number |
| `Alt+B` | `bookmark_toggle` | Toggle bookmark on current line |
| `Alt+Down` | `bookmark_next` | Jump to next bookmark |
| `Alt+Up` | `bookmark_prev` | Jump to previous bookmark |
| `Alt+C` | `bookmark_clear` | Clear all bookmarks across workspace |
| `Alt+Q` | `quick_switch` | Open Quick File Switcher modal |
| `Alt+E` | `file_explorer` | Open Workspace File Explorer modal |
| `Alt+W` | `workspace_open` | Switch active workspace directory |
| `Alt+S` | `session_save` | Save active workspace session to disk |
| `Alt+R` | `session_restore` | Restore previously saved workspace session |

### Project Tooling (Phase 7)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Ctrl+Shift+B` | `project_build` | Run project build task (`.claw/project.conf`) |
| `Ctrl+Shift+T` | `project_test` | Run project test task |
| `Ctrl+Shift+O` | `project_output` | Toggle captured build/test output log overlay |
| `Ctrl+Shift+D` | `project_diagnostics` | Open interactive compiler diagnostics navigator |
| `Ctrl+Down` | `project_diagnostics_next` | Jump to next compiler error / warning |
| `Ctrl+Up` | `project_diagnostics_previous` | Jump to previous compiler error / warning |
| `Ctrl+Shift+P` | `project_dashboard` | Open comprehensive project dashboard |

### IDE Foundation (Phase 8)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Ctrl+W` | `buffer_close` | Close current file buffer |
| `Ctrl+Tab` | `buffer_next` | Switch to next open buffer (MRU order) |
| `Ctrl+Shift+Tab` | `buffer_prev` | Switch to previous open buffer |
| `Ctrl+1` .. `Ctrl+9` | `buffer_1` .. `buffer_9` | Direct switch to buffer slots 1 through 9 |
| `Ctrl+\` | `split_vertical` | Split active viewport vertically into two panes |
| `Ctrl+-` | `split_horizontal` | Split active viewport horizontally into two panes |
| `Alt+O` | `pane_switch` | Switch active focus between split panes |
| `Ctrl+\`` | `terminal_toggle` | Toggle integrated pseudo-terminal drawer |
| `Ctrl+Shift+S` | `symbol_search` | Open workspace symbol search overlay |

### Source Control Platform (Phase 9)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Ctrl+Shift+G` / `Alt+5` | `git_dashboard` | Open Git Repository Dashboard modal |
| `Ctrl+Shift+K` | `git_diff` | Open Git Diff Viewer for active buffer or repository |
| `Ctrl+Shift+L` | `git_log` | Open Git Commit History Log viewer |
| `Ctrl+Shift+C` | `git_commit` | Open Git Commit Dialog |
| `Ctrl+Shift+R` | `git_branch` | Open Git Branch Management modal |
| `Ctrl+Shift+Z` | `git_stash` | Open Git Stash Management modal |
| `Ctrl+G` | `git_add` | Stage active file in git index |
| `Ctrl+T` | `git_restore` | Discard / restore changes in active file |
| `Ctrl+U` | `git_unstage` | Unstage active file from git index |
| `Ctrl+B` | `git_blame` | Open Git Blame viewer for active file |

### Customization & Plugins (Phases 3 & 6)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Alt+T` | `theme_next` | Cycle to next theme |
| `Alt+1` | `statusbar_settings` | Open status bar configuration overlay |
| `Alt+2` | `layout_settings` | Open editor layout configuration overlay |
| `Alt+3` | `theme_maker` | Open interactive theme designer |
| `Alt+4` | `theme_manager` | Open installed theme manager |
| `Ctrl+L` | `plugin_list` | Show loaded plugins in status bar |
| `Ctrl+K` | `plugin_reload` | Hot-reload all installed plugins |
| `Alt+I` | `plugin_info` | Display plugin system metadata |
| `Alt+M` | `plugin_manager` | Open interactive Plugin Dashboard |
| `Ctrl+V` | `plugin_toggle` | Toggle active plugin state |
| `Alt+H` | `plugin_health` | Display plugin health diagnostic summary |
| `Ctrl+Shift+H` | `plugin_help` | Show plugin command quick reference |

### Intelligent IDE Services (Phase 11)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Ctrl+Space` | `lsp_completion` | Trigger context-aware code completion popup |
| `Ctrl+]` | `lsp_definition` | Jump to definition of symbol under cursor |
| `Alt+K` | `lsp_hover` | Display hover documentation and type signature overlay |
| `Alt+Shift+F` | `lsp_references` | Find all references across open buffers and workspace |
| `Alt+Enter` | `lsp_code_action` | Open QuickFix and refactoring code actions modal |
| `Alt+0` | `lsp_diagnostics` | Display active document diagnostics count |

### Debug Adapter Protocol (Phase 12)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `F9` | `dap_breakpoint_toggle` | Toggle breakpoint on current line with gutter indicator |
| `F5` | `dap_continue` | Start debugging or continue execution |
| `F10` | `dap_step_over` | Step over current line / statement |
| `F11` | `dap_step_into` | Step into function call |
| `Shift+F11` | `dap_step_out` | Step out of current function scope |
| `Shift+F5` | `dap_stop` | Stop active debug session and reset state |
| `Alt+V` | `dap_dashboard` | Open Debugger Dashboard (threads, call stack, variables) |

### Remote VFS & Project Templates (Phase 12)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Ctrl+Shift+U` | `remote_open` | Open remote file prompt (`claw://`, `sftp://`, `ssh://`) |
| `Alt+N` | `project_new` | Open interactive Project Creation & Scaffolding Wizard |

### Extension Marketplace & Ecosystem (Phase 13)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Ctrl+Shift+M` | `marketplace` | Open Extension Marketplace browser modal |
| `Alt+Shift+M` | `package_manager` | Open Package Manager view |

### Swarm Intelligence & Teamwork (Phases 14 & 15)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Alt+Shift+W` | `swarm_dashboard` | Open Swarm Intelligence Dashboard modal |
| `Alt+Shift+C` | `teamwork_chat` | Open Teamwork Collaboration & Chat modal |

### Planning, Performance & ClawOS (Phases 16–18)

| Keybinding | Action | Description |
|------------|--------|-------------|
| `Alt+Shift+P` | `plan_dashboard` | Open Project Planning & Roadmap Goal Dashboard |
| `Alt+Shift+B` | `boost_toggle` | Toggle Turbo Boost Engine on/off |
| `Alt+Shift+T` | `boost_dashboard` | Open Turbo Boost Performance Telemetry HUD |
| `Alt+Shift+O` | `os_info` | Open ClawOS Platform Convergence Dashboard |

---

## Phase Progress

|  Phase   |        Focus Area           | Status      |                     Description                            |
|----------|-----------------------------|-------------|------------------------------------------------------------|
| Phase 1  | Core Editor Foundation      | Complete    | Core editing architecture and terminal interaction systems |
| Phase 2  | Productivity Foundation     | Complete    | Essential productivity and workflow features               |
| Phase 3  | Developer Platform          | Complete    | Git integration, plugins, and developer tooling            |
| Phase 4  | Advanced Editing Layer      | Complete    | Intelligent editing and automation capabilities            |
| Phase 5  | Workspace Environment       | Complete    | Project workspaces, file explorer, session & navigation    |
| Phase 6  | Customization Platform      | Complete    | Themes, profiles, and editor personalization               |
| Phase 7  | Project Tooling             | Complete    | Development automation and project utilities               |
| Phase 8  | IDE Foundation              | Complete    | Multi-buffer editing and IDE infrastructure                |
| Phase 9  | Source Control Platform     | Complete    | Git integration, branching, stash, diff and history        |
| Phase 10 | Language Ecosystem          | Complete    | Multi-language syntax, AST indenter and tooling            |
| Phase 11 | Intelligent IDE Services    | Complete    | LSP client, diagnostics, completion, hover, references     |
| Phase 12 | Advanced Platform Services  | Complete    | DAP debugger, remote VFS, project templates & scaffolding  |
| Phase 13 | Claw Ecosystem              | Complete    | Extension packaging, SHA-256 signatures, marketplace UI    |
| Phase 14 | Swarm Intelligence          | Complete    | Autonomous multi-agent coordination, proposal diffs, voting |
| Phase 15 | Real-Time Teamwork          | Complete    | Peer presence, multi-cursor viewport rendering, team chat   |
| Phase 16 | Planning & Goals            | Complete    | Milestone tracking, cyclical status progression, metrics    |
| Phase 17 | Turbo Boost Engine          | Complete    | Dirty-row cache bitmask, ANSI compression, scratch arena    |
| Phase 18 | ClawOS Platform Convergence | Complete    | System diagnostics, toolchain self-hosting, ClawOS ready    |

---

## LICENSE

MIT License

Copyright (c) 2026 Aryan Gupta & Pranav Chauhan

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

---

## Authors

Aryan Gupta
Pranav Chauhan

Project: Claw
Language: C
Platform: Linux
