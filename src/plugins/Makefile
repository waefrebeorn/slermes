#
# Makefile for example dynamic plugins
# Build each plugin as a .so file using the typed plugin API.
#
# Usage:
#   make          — build all plugin .so files
#   make install  — copy .so + .yaml to ~/.slermes/plugins/
#   make clean    — remove .so files
#

CC       = gcc
CFLAGS   = -O2 -fPIC -Wall -Wextra -I ../../include -I ../../lib/libplugin
LDFLAGS  = -shared -ldl

PLUGIN_SRC = plugin_honcho.c plugin_kanban.c plugin_spotify.c plugin_security_guidance.c
PLUGIN_SO  = plugin_honcho.so plugin_kanban.so plugin_spotify.so plugin_security_guidance.so
YAML_FILES = honcho-memory.yaml kanban-board.yaml spotify-control.yaml

.PHONY: all install clean

all: $(PLUGIN_SO)

plugin_honcho.so: plugin_honcho.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

plugin_kanban.so: plugin_kanban.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

plugin_spotify.so: plugin_spotify.c
	$(CC) $(CFLAGS) $(LDFLAGS) -DSPOTIFY_PLUGIN_VERSION=\\\"1.0.0\\\" -o $@ $<

plugin_security_guidance.so: plugin_security_guidance.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

install: all
	@mkdir -p ~/.hermes/plugins
	cp $(PLUGIN_SO) ~/.slermes/plugins/
	cp $(YAML_FILES) ~/.slermes/plugins/
	@echo "Plugins installed to ~/.slermes/plugins/"
	@echo "Add to your config.yaml:"
	@echo "  plugin:"
	@echo "    dirs: \\\"~/.slermes/plugins\\\""
	@echo "    enabled: \\\"honcho-memory,kanban-board,spotify-control,security-guidance\\\""

clean:
	rm -f $(PLUGIN_SO)
