# AMIPASS - build file
#
#   make cli     command-line tool (Linux/macOS, full pipeline) -> ./amipass_cli
#   make macos   native macOS GUI bundle                         -> ./AMIPASS.app
#
# Windows has no make target here: run build_windows.bat (MSVC) or see the
# MinGW one-liner in README.md.

CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra

CLI_SRC = decoder.c fwscan_common.c fwscan_posix.c main_cli.c

.PHONY: cli macos clean

cli: $(CLI_SRC)
	$(CC) $(CFLAGS) -o amipass_cli $(CLI_SRC)

macos:
	./build_macos.sh

clean:
	rm -rf amipass_cli amipass AMIPASS.app *.o
