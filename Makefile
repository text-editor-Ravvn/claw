CC ?= gcc
TARGET = claw
CPPFLAGS += -Iinclude -D_DARWIN_C_SOURCE -D_POSIX_C_SOURCE=200809L
CFLAGS ?= -Wall -Wextra -std=c11 -g
override CFLAGS += $(CPPFLAGS)
SANITIZER_FLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

SRC = src/main.c \
      src/editor/editor.c \
      src/input/input.c \
      src/input/rawmode.c \
      src/buffer/buffer.c \
      src/buffer/row.c \
      src/buffer/cursor.c \
      src/render/render.c \
      src/ui/statusbar.c \
	  src/layout/layout.c \
      src/fileio/fileio.c \
	  src/viewport/viewport.c \
	  src/search/search.c \
	  src/history/history.c \
	  src/config/config.c \
	  src/utils/string_utils.c \
	  src/keymap/keymap.c \
	  src/keymap/parser.c \
	  src/command/command.c \
	  src/highlight/highlight.c \
	  src/git/git.c \
	  src/git/git_views.c \
	  src/plugin/plugin.c \
	  src/plugin/plugin_commands.c \
	  src/plugin/plugin_api.c \
	  src/brackets.c \
	  src/indent.c \
	  src/workspace/workspace.c \
	  src/workspace/recent.c \
	  src/workspace/session.c \
	  src/workspace/bookmark.c \
	  src/workspace/explorer.c \
	  src/workspace/file_switcher.c \
	  src/workspace/project.c \
	  src/buffer/buffer_manager.c \
	  src/layout/split.c \
	  src/terminal/terminal.c \
	  src/workspace/symbols.c \
	  src/theme/theme.c \
	  src/lsp/lsp.c \
	  src/lsp/lsp_views.c \
	  src/dap/dap.c \
	  src/dap/dap_views.c \
	  src/remote/remote.c \
	  src/templates/templates.c \
	  src/marketplace/marketplace.c \
	  src/marketplace/marketplace_views.c \
	  src/marketplace/package.c \
	  src/swarm/swarm.c \
	  src/swarm/swarm_views.c \
	  src/teamwork/teamwork.c \
	  src/teamwork/teamwork_views.c \
	  src/plan/plan.c \
	  src/plan/plan_views.c \
	  src/boost/boost.c \
	  src/boost/boost_views.c \
	  src/os/os.c \
	  src/os/os_views.c

OBJ = $(SRC:.c=.o)

.PHONY: all run debug asan test clean rebuild splash

all: $(TARGET)

splash:
	$(MAKE) -C tools/native_splash

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET)

debug: clean
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

asan: clean
	$(CC) $(CFLAGS) $(SANITIZER_FLAGS) $(SRC) -o $(TARGET)

test:
	$(CC) $(CFLAGS) tests/buffer_test.c src/buffer/buffer.c src/buffer/row.c src/buffer/cursor.c src/history/history.c src/config/config.c src/utils/string_utils.c -o buffer_test
	./buffer_test
	$(CC) $(CFLAGS) tests/file_test.c src/fileio/fileio.c src/buffer/buffer.c src/buffer/row.c src/buffer/cursor.c src/history/history.c src/plugin/plugin_api.c src/config/config.c src/utils/string_utils.c -o file_test
	./file_test
	$(CC) $(CFLAGS) tests/input_test.c src/input/input.c src/keymap/keymap.c src/keymap/parser.c src/utils/string_utils.c -o input_test
	./input_test
	$(CC) $(CFLAGS) tests/workspace_test.c src/workspace/workspace.c src/config/config.c src/utils/string_utils.c -o workspace_test
	./workspace_test
	$(CC) $(CFLAGS) tests/session_test.c src/workspace/session.c src/workspace/workspace.c src/workspace/recent.c src/utils/string_utils.c src/config/config.c -o session_test
	./session_test
	$(CC) $(CFLAGS) tests/bookmark_test.c src/workspace/bookmark.c -o bookmark_test
	./bookmark_test
	$(CC) $(CFLAGS) tests/phase5_integration_test.c src/workspace/workspace.c src/workspace/recent.c src/workspace/session.c src/workspace/bookmark.c src/workspace/file_switcher.c src/workspace/explorer.c src/config/config.c src/utils/string_utils.c -o phase5_test
	./phase5_test
	$(CC) $(CFLAGS) tests/project_test.c src/workspace/project.c -o project_test
	./project_test
	$(CC) $(CFLAGS) tests/phase8_test.c src/buffer/buffer_manager.c src/buffer/buffer.c src/buffer/cursor.c src/layout/split.c src/terminal/terminal.c src/workspace/symbols.c src/input/input.c src/keymap/keymap.c src/keymap/parser.c src/workspace/workspace.c src/workspace/project.c src/workspace/recent.c src/config/config.c src/utils/string_utils.c -o phase8_test
	./phase8_test
	$(CC) $(CFLAGS) tests/git_test.c src/git/git.c src/git/git_views.c src/buffer/buffer_manager.c src/buffer/buffer.c src/buffer/cursor.c src/layout/split.c src/terminal/terminal.c src/workspace/symbols.c src/input/input.c src/keymap/keymap.c src/keymap/parser.c src/workspace/workspace.c src/workspace/project.c src/workspace/recent.c src/config/config.c src/utils/string_utils.c -o git_test
	./git_test
	$(CC) $(CFLAGS) tests/phase10_test.c src/highlight/highlight.c src/buffer/buffer.c src/buffer/row.c src/buffer/cursor.c src/history/history.c src/config/config.c src/utils/string_utils.c src/theme/theme.c src/buffer/buffer_manager.c -o phase10_test
	./phase10_test
	$(CC) $(CFLAGS) tests/phase11_test.c src/lsp/lsp.c src/lsp/lsp_views.c src/buffer/buffer.c src/buffer/row.c src/buffer/cursor.c src/history/history.c src/buffer/buffer_manager.c src/workspace/symbols.c src/workspace/workspace.c src/workspace/project.c src/config/config.c src/utils/string_utils.c -o phase11_test
	./phase11_test
	$(CC) $(CFLAGS) tests/phase12_test.c src/dap/dap.c src/dap/dap_views.c src/remote/remote.c src/templates/templates.c src/buffer/buffer.c src/buffer/row.c src/buffer/cursor.c src/history/history.c src/buffer/buffer_manager.c src/config/config.c src/utils/string_utils.c -o phase12_test
	./phase12_test
	$(CC) $(CFLAGS) tests/phase13_test.c src/marketplace/package.c src/marketplace/marketplace.c src/marketplace/marketplace_views.c src/config/config.c src/utils/string_utils.c -o phase13_test
	./phase13_test
	$(CC) $(CFLAGS) tests/phase14_test.c src/swarm/swarm.c src/swarm/swarm_views.c -o phase14_test
	./phase14_test
	$(CC) $(CFLAGS) tests/phase15_test.c src/teamwork/teamwork.c src/teamwork/teamwork_views.c -o phase15_test
	./phase15_test
	$(CC) $(CFLAGS) tests/phase16_test.c src/plan/plan.c src/plan/plan_views.c -o phase16_test
	./phase16_test
	$(CC) $(CFLAGS) tests/phase17_test.c src/boost/boost.c src/boost/boost_views.c -o phase17_test
	./phase17_test
	$(CC) $(CFLAGS) tests/phase18_test.c src/os/os.c src/os/os_views.c -o phase18_test
	./phase18_test
	$(CC) $(CFLAGS) tests/bugfixes_test.c src/buffer/buffer.c src/buffer/row.c src/buffer/cursor.c src/buffer/buffer_manager.c src/history/history.c src/fileio/fileio.c src/search/search.c src/viewport/viewport.c src/input/input.c src/keymap/keymap.c src/keymap/parser.c src/boost/boost.c src/os/os.c src/plan/plan.c src/marketplace/package.c src/config/config.c src/utils/string_utils.c -o bugfixes_test
	./bugfixes_test
	rm -f buffer_test file_test input_test workspace_test session_test bookmark_test phase5_test project_test phase8_test git_test phase10_test phase11_test phase12_test phase13_test phase14_test phase15_test phase16_test phase17_test phase18_test bugfixes_test

clean:
	rm -f $(OBJ) $(TARGET) buffer_test file_test input_test workspace_test session_test bookmark_test phase5_test project_test phase8_test git_test phase10_test phase11_test phase12_test phase13_test phase14_test phase15_test phase16_test phase17_test phase18_test bugfixes_test

rebuild: clean all

