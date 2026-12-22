# ── Build Targets ──────────────────────────────────────────────────
# Binary link targets: slermes, phase targets, desktop, tui, static, fuzz, desktop-gui
# Included by top-level Makefile. Expected vars: CC, CFLAGS, LDFLAGS, PLATFORM_LDFLAGS, LIBS

.PHONY: all phase1 phase2 phase3 phase4 phase5 libs tui desktop desktop-gui web_server static fuzz install

all: phase5

# Phase targets enforce ordering for link-time dependencies only (objects compile in parallel via -j)
phase1: $(PHASE1_OBJ)
	@echo "Phase 1 complete: $(words $(PHASE1_OBJ)) objects"

phase2: $(PHASE2_OBJ)
	@echo "Phase 2 complete: $(words $(PHASE2_OBJ)) objects"

phase3: $(PHASE3_OBJ)
	@echo "Phase 3 complete: $(words $(PHASE3_OBJ)) objects"

phase4: $(PHASE4_OBJ)
	@echo "Phase 4 complete: $(words $(PHASE4_OBJ)) objects"

phase5: slermes
	@echo "Phase 5 complete: slermes binary built"

# Main binary link
WHISPER_LIBS := $(wildcard lib/whisper_cpp/lib/libwhisper.a lib/whisper_cpp/lib/libggml.a lib/whisper_cpp/lib/libggml-base.a lib/whisper_cpp/lib/libggml-cpu.a)
# When whisper is available: replace stubs with real wrapper; otherwise keep stubs
# C11 Whisper: pure C11 replacement for whisper.cpp C++ wrapper
C11_WHISPER_OBJ = lib/c11_whisper/c11_whisper_model.o lib/c11_whisper/c11_whisper_math.o lib/c11_whisper/c11_whisper_encoder.o lib/c11_whisper/c11_whisper_compat.o
WHISPER_EXTRA_OBJ := $(if $(WHISPER_LIBS),$(C11_WHISPER_OBJ))

# ── Object lists the link lines above reference ─────────────────────
# Every $(VAR) named on a link line must be DEFINED. GNU make expands an
# undefined variable to the empty string, so an omitted definition does not
# fail -- it silently drops objects from the link. These four were referenced
# by slermes/tui/desktop/desktop-gui and defined nowhere.

# The pet objects already ride in CUPBOARD_PORT_MISC (see objects.mk), which is
# part of PORT_OBJ. Defining PET_OBJ as those objects would link them twice, so
# it is deliberately empty and the link lines keep working unchanged.
PET_OBJ =

# src/desktop_*.c does not build on this toolchain yet: desktop_app.c uses
# ICC_EDIT_CLASSES, which is not a Win32 commctrl constant. Until that is
# fixed the desktop targets cannot carry objects, and saying so beats an
# invisible empty expansion.
DESKTOP_CORE_OBJ =
DESKTOP_APP_OBJ =
DESKTOP_GUI_OBJ =
DESKTOP_LIBS_FILTER =

# These targets are documented in `make help` but their objects do not exist yet, so they used to
# link an empty object list and report success. The guard below makes invoking them FAIL with the
# reason instead -- and stays silent for every other target, instead of printing a warning on each
# make invocation (which trained everyone to ignore the line above real errors).
ifeq ($(strip $(DESKTOP_CORE_OBJ)$(DESKTOP_APP_OBJ)$(DESKTOP_GUI_OBJ)),)
DESKTOP_UNAVAILABLE := 1
endif

.PHONY: check-desktop-available
check-desktop-available:
ifdef DESKTOP_UNAVAILABLE
	@echo "ERROR: this desktop target cannot link: no desktop objects build yet."
	@echo "       src/desktop_*.c does not compile (ICC_EDIT_CLASSES); the surface is not ported."
	@echo "       Nothing was built. Use 'make slermes' for the CLI binary."
	@exit 1
endif

# Ordering-only targets. Object compilation is parallel via -j, so these
# exist to sequence links; they carry no object list of their own.
PHASE1_OBJ =
PHASE2_OBJ =
PHASE3_OBJ =
PHASE4_OBJ =
LIB_OBJ_FILTERED := $(if $(WHISPER_LIBS),$(filter-out lib/whisper_cpp/whisper_stubs.o,$(LIB_OBJ)),$(LIB_OBJ))
# Detect system ncurses libs (full paths — app_desktop.o always needs them)
# Discovered, not hardcoded: one distro's /usr/lib/x86_64-linux-gnu path broke every other box
# and silently produced an empty link line. pkg-config first, then -l names.
NCURSES_LIBS := $(shell pkg-config --libs ncursesw 2>/dev/null)
PANEL_LIBS   := $(shell pkg-config --libs panelw 2>/dev/null)
TINFO_LIBS   := $(shell pkg-config --libs tinfo 2>/dev/null)
# On Windows the paths above never match, so the ncurses cluster was silently left out of the
# link line and every TUI translation unit failed with `undefined reference to __imp_wattr_on`
# and 68 friends. MSYS2's native Win32 ncurses is ABI-compatible with the winlibs toolchain.
ifeq ($(NCURSES_LIBS),)
  ifneq ($(wildcard C:/msys64/mingw64/lib/libncursesw.a),)
    # Absolute archive paths, NOT `-LC:/msys64/mingw64/lib -lncursesw`: that -L prepends
    # MSYS2's msvcrt-flavoured library directory to the SEARCH PATH, so the toolchain's own
    # `-lmingwex`, `-lucrtbase` and `-lstdc++` resolve to the MSYS2 copies, `libmsvcrt.a` gets
    # pulled in, and the binary ends up importing msvcrt.dll alongside ucrtbase.dll. mingw's
    # printf then locks a UCRT FILE* with msvcrt's _lock and dies in msvcrt!_lock: `slermes
    # --version` segfaulted with every traceback bottoming out in `main`. Naming the archives
    # keeps the search path clean.
    NCURSES_LIBS := C:/msys64/mingw64/lib/libncursesw.a
    PANEL_LIBS   := C:/msys64/mingw64/lib/libpanelw.a
    # These archives already carry the terminfo symbols; there is no separate libtinfo on Windows,
    # so the `-ltinfo` fallback below must not fire (it made `make tui` fail with
    # "cannot find -ltinfo" after 1,700 objects had already linked).
    TINFO_IS_BUNDLED := 1
  endif
endif
# The link line carries every object in the tree, which blows past the Windows
# command-line limit (~32k); gcc then reports "Argument list too long" and the
# build dies at the final step with all objects already compiled. Put the
# object list in a response file and pass @file instead.
#
# The list lives in a variable so `make print-objs` can hand the identical
# closure to the oracle runner. The response file is created and deleted inside
# one recipe, so `make -n` never produces it and a consumer that extracts the
# link command verbatim references a file that does not exist.
# Duplicate definitions are resolved after compilation, never by unlinking a file: the losing
# copy of a symbol is made local to its own object with objcopy. Because a rebuild restores the
# global symbol, this must run immediately before the link, every time.
#
# The interpreter is resolved by build/find-python.sh (PYTHON): an earlier probe hardcoded one
# box's venv paths, the Windows Store `python3` alias exists on PATH but exits 49, and the recipe
# then failed with 127 while `|| true` swallowed it -- the link died with 50+ "multiple definition"
# errors that read like a source conflict. find-python.sh RUNS each candidate, so a stub is
# rejected; and the failure is no longer swallowed: without localization the link cannot succeed.
PYTHON_FOR_DEDUP ?= $(PYTHON)
DEDUP_CMD = @if [ -z "$(PYTHON_FOR_DEDUP)" ]; then echo "  DEDUP: no working python on PATH (set PYTHON_FOR_DEDUP=...)"; exit 1; fi; $(PYTHON_FOR_DEDUP) scripts/localize_dupes.py --write >build/.dedup.log 2>&1 || { echo "  DEDUP: FAIL -- see build/.dedup.log"; exit 1; }
# The entry point is not a symbol to be decided by a heuristic: src/main.o owns main/WinMain and
# the desktop launcher variants (main_desktop.c, desktop_gui.c, desktop_app.c) must not win.
ENTRY_FIX = -@objcopy --globalize-symbol=main --globalize-symbol=WinMain --globalize-symbol=SDL_main src/main.o \
             2>/dev/null || true; \
           for o in src/main_desktop.o src/desktop_gui.o src/desktop_app.o src/web_server.o src/agent/test_omarchy_usage_main.o; do \
             [ -f $$o ] && objcopy --localize-symbol=main --localize-symbol=WinMain --localize-symbol=SDL_main $$o 2>/dev/null || true; \
           done

SLERMES_OBJS = $(PHASE5_OBJ) src/main.o $(SLERMES_CLI_PORT_OBJ) $(SLERMES_CLI_PORT_EXTRA_OBJ) $(PORT_OBJ) $(PET_OBJ) $(DESKTOP_CORE_OBJ) $(LIB_OBJ_FILTERED) $(WHISPER_EXTRA_OBJ)
# The recipes below decide the entry point and the duplicate resolution, so a change to this
# makefile must force a relink -- otherwise an edit to ENTRY_FIX/DEDUP is silently ignored because
# every object is already newer than the binary.
# curses is our own now (lib/libcurses); the filter keeps only a stray -L path.
# NOTE: this comment sits on its OWN line. It used to be spliced into the middle
# of the $(CC) continuation below, so the shell saw a `#` that swallowed the rest
# of that logical line and then tried to RUN the following continuation as a
# command -- `make: *** [build/targets.mk:115: slermes] Error 127 (ignored)` --
# which meant the curses/panel/whisper flags never reached the link at all.
slermes: $(SLERMES_OBJS) build/targets.mk build/objects.mk
	@: > slermes.link.rsp; for o in $^; do case "$$o" in *.mk) continue;; esac; echo $$o >> slermes.link.rsp; done
	$(DEDUP_CMD)
	$(ENTRY_FIX)
	$(CC) $(CFLAGS) -o $@ @slermes.link.rsp -lucrtbase $(filter-out -lz -lpthread,$(LDFLAGS) $(PLATFORM_LDFLAGS) $(LIBS)) -L C:/winlibs/extra-libs -lstdc++ -lcomctl32 -lbcrypt -lcrypt32 -lmingwex -lws2_32 C:/winlibs/mingw64/x86_64-w64-mingw32/lib/libmingw32.a C:/winlibs/mingw64/x86_64-w64-mingw32/lib/libmingwex.a -lgdi32 -lopengl32 \
		$(filter-out -lncursesw -lncurses -lpanelw -lpanel -ltinfo,$(NCURSES_LIBS) $(PANEL_LIBS) $(TINFO_LIBS)) \
		$(if $(WHISPER_LIBS),$(WHISPER_LIBS))
	@rm -f slermes.link.rsp
	@$(PYTHON_FOR_DEDUP) scripts/verify_objects.py --fail-on-drift >build/.objgate.log 2>&1 || \
	  { echo "  OBJECT GATE: FAIL -- an object does not define what its source defines"; \
	    tail -8 build/.objgate.log; \
	    echo "  (rebuild the named objects: python scripts/verify_objects.py --fix && make)"; \
	    rm -f build/.objgate.log; exit 1; }
	@rm -f build/.objgate.log
	@echo "  slermes binary: $@ $$(ls -lh $@ | awk '{print $$5}')$(if $(WHISPER_LIBS), with whisper, without whisper)"

# Print the resolved slermes object closure, one per line. Consumed by
# tests/oracle/runners/run_oracle.sh, which links a harness against the same
# objects the shipped binary uses.
.PHONY: print-objs
print-objs:
	@for o in $(SLERMES_OBJS); do echo $$o; done

# ncurses full-screen TUI build (shared libs from system)
# The TUI links REAL ncurses (NCURSES_LIBS below), so our own curses shim must not also be linked:
# curses_compat.o defines stdscr/acs_map/LINES, and libncursesw.a defines them too, which ld reports
# as "multiple definition of `stdscr'" after 1,700 objects have already linked.
TUI_LIB_OBJ = $(filter-out lib/libcurses_widget/curses_widget.o lib/libcurses/curses_compat.o, $(LIB_OBJ_FILTERED)) lib/libcurses_widget/curses_widget_tui.o
tui: $(PHASE5_OBJ) $(TUI_OBJ) src/main.o $(SLERMES_CLI_PORT_OBJ) $(SLERMES_CLI_PORT_EXTRA_OBJ) $(PORT_OBJ) $(PET_OBJ) $(DESKTOP_CORE_OBJ) src/chat_render.o src/chat_composer.o $(TUI_LIB_OBJ) $(WHISPER_EXTRA_OBJ)
	@# The object list is ~1700 files and Windows caps a command line at ~32k, so the link died with
	@# "ccache: Argument list too long" (the slermes link already uses a response file for this). Write
	@# the objects to one too.
	@rm -f tui.link.rsp; for o in $^; do echo $$o >> tui.link.rsp; done
	$(CC) $(CFLAGS) -DHAS_NCURSES_TUI -o slermes-tui @tui.link.rsp $(LDFLAGS) $(PLATFORM_LDFLAGS) $(LIBS) $(WS_LIBS) $(if $(wildcard $(ALSA_LIB)),-lasound,) \
		-L lib/syslib -L lib/libncurses/lib \
		-Wl,--start-group $(if $(NCURSES_LIBS),$(NCURSES_LIBS),-lncursesw) $(if $(PANEL_LIBS),$(PANEL_LIBS)) $(if $(TINFO_LIBS),$(TINFO_LIBS),$(if $(TINFO_IS_BUNDLED),,-ltinfo)) -Wl,--end-group -lstdc++ \
		$(if $(WHISPER_LIBS),$(WHISPER_LIBS))
	@rm -f tui.link.rsp
	@echo "slermes-tui built with ncurses TUI support"

# C11 Desktop App build (ncurses-based, replaces Electron/TS shell)
desktop: check-desktop-available $(DESKTOP_APP_OBJ) $(filter-out $(DESKTOP_LIBS_FILTER), $(LIB_OBJ_FILTERED)) $(WHISPER_EXTRA_OBJ) lib/libdb/sqlite3.o
	$(CC) $(CFLAGS) -o slermes-desktop $^ $(LDFLAGS) $(PLATFORM_LDFLAGS) $(LIBS) \
		$(NCURSES_LIBS) $(TINFO_LIBS) $(PANEL_LIBS) -lstdc++ \
		$(shell pkg-config --libs sdl2 SDL2_ttf 2>/dev/null) -lasound \
		$(if $(WHISPER_LIBS),$(WHISPER_LIBS))
	@echo "slermes-desktop built — C11 Desktop App (replaces Electron shell)"

# Custom GUI desktop (SDL2-based, our own framework)
# Mirrors the ncurses `desktop` target: full SDL GUI application object set +
# the shared lib objects, so all app_state/session_db/sidebar/chat_view/titlebar/
# event_handling/hud/desktop_controller/pet_ui symbols resolve.
# The pet subsystem's from-scratch PNG decoder (libpngdec) rides on wubuzip's
# DEFLATE inflate + CRC32 — those objects are in DEPS_OBJ, so the GUI links
# them explicitly.
WUBUZIP_OBJ = lib/libwubuoffice/src/wubuzip/inflate.o lib/libwubuoffice/src/wubuzip/huffman.o \
    lib/libwubuoffice/src/wubuzip/crc.o lib/libwubuoffice/src/wubuzip/bit.o \
    lib/libwubuoffice/src/wubuzip/block.o lib/libwubuoffice/src/wubuzip/fixed.o \
    lib/libwubuoffice/src/wubuzip/canon.o lib/libwubuoffice/src/wubuzip/fixedcode.o \
    lib/libwubuoffice/src/wubuzip/limitcode.o

desktop-gui: check-desktop-available $(DESKTOP_GUI_OBJ) $(PET_OBJ) $(WUBUZIP_OBJ) $(filter-out $(DESKTOP_LIBS_FILTER), $(LIB_OBJ_FILTERED)) $(WHISPER_EXTRA_OBJ)
	$(CC) $(CFLAGS) $(DESKTOP_GUI_CFLAGS) -o slermes-desktop-gui $^ $(LDFLAGS) $(PLATFORM_LDFLAGS) $(LIBS) \
		$(DESKTOP_GUI_LIBS) -lstdc++ \
		$(if $(NCURSES_LIBS),$(NCURSES_LIBS),-lncursesw) $(if $(PANEL_LIBS),$(PANEL_LIBS)) $(if $(TINFO_LIBS),$(TINFO_LIBS),$(if $(TINFO_IS_BUNDLED),,-ltinfo)) \
		$(if $(WHISPER_LIBS),$(WHISPER_LIBS))
	@echo "slermes-desktop-gui built — custom graphical desktop app"

# Standalone web server binary (src/web_server.c — its own main()).
# Self-contained HTTP/WS implementation; pulls in sqlite3 + openssl + json +
# http + crypto + base64 + skills libs, plus a few slermes core helpers.
# web_update.o defines web_update_check_json(), which web_server.c calls; it was in no object
# list, so the target could never link.
# web_server.c is a real socket server: select/recv/socket/htons resolve through ws2_32 on
# Windows. The slermes link already carries it; this target did not, so it failed on the first
# __imp_select.
WS_LIBS := -lws2_32 -lbcrypt -lcrypt32 -lgdi32 -lcomctl32 -lopengl32

# ALSA only exists on Linux; the TUI recipe used to pass -lasound unconditionally, so on Windows the
# link stopped at "cannot find -lasound" -- the last error of six in that target.
ALSA_LIB := $(firstword $(wildcard /usr/lib/x86_64-linux-gnu/libasound.so* /usr/lib/libasound.so*))

WEB_SERVER_OBJ := src/web_server.o src/slermes_home.o src/skills/skills_parser.o src/cli/paths.o \
                  src/slermes_cli/web_update.o src/slermes_cli/web_server_paths.o \
                  src/slermes_cli/web_server.o src/cli/slermes_home_override.o \
                  src/plugins/platforms/yuanbao/web_git.o src/slermes_cli/web_server_schema_path.o \
                  src/slermes_constants_scratch_stuck.o src/agent/logger.o
web_server: $(WEB_SERVER_OBJ) $(filter-out lib/libtranscribe/transcribe.o, $(LIB_OBJ_FILTERED)) $(WHISPER_EXTRA_OBJ)
	@# ENTRY_FIX above localizes `main` in src/web_server.o so the slermes binary owns the entry point,
	@# and objcopy rewrites the FILE -- so after any `make slermes`, linking this target fails with
	@# "undefined reference to WinMain" even though src/web_server.c does define main. Globalize it back
	@# for this link; the next `make slermes` localizes it again.
	@objcopy --globalize-symbol=main --globalize-symbol=WinMain src/web_server.o 2>/dev/null || true
	$(CC) $(CFLAGS) -o web_server $^ $(LDFLAGS) $(PLATFORM_LDFLAGS) $(LIBS) \
		-lssl -lcrypto -lz -lm -lpthread -lstdc++ \
		$(WS_LIBS) \
		$(if $(WHISPER_LIBS),$(WHISPER_LIBS))
	@echo "web_server built — standalone Slermes web/dashboard server"

.PHONY: web_server

# Static linking target — single binary with no runtime deps beyond kernel
static: CFLAGS += -static -Os -s
static: LDFLAGS += -static
static: $(PHASE5_OBJ) src/main.o $(LIB_OBJ)
	$(CC) $(CFLAGS) -o slermes-static $^ $(LDFLAGS) -lssl -lcrypto -ldl -lpthread -lz -lm 2>/dev/null \
	  || (echo "NOTE: Static build requires static versions of libssl/libcrypto."; \
	      echo "On Debian/Ubuntu: apt-get install libssl-dev (provides .a files)"; \
	      echo "On Alpine: apk add openssl-dev (static by default)"; \
	      $(CC) $(CFLAGS) -o slermes-static $^ $(LDFLAGS) $(LIBS) -static 2>/dev/null \
	      && echo "Static build succeeded (dynamic openssl fallback)" \
	      || echo "Static build failed — ensure static libraries are installed")
	@test -f slermes-static && echo "Static binary: slermes-static ($(shell ls -lh slermes-static | awk '{print $$5}'))" || true

# Fuzz test harness
fuzz: CFLAGS += -DFUZZ_TESTING -O1 -g
fuzz: tests/fuzz_harness.o $(LIB_OBJ)
	$(CC) $(CFLAGS) $(LIB_INCS) -o slermes-fuzz tests/fuzz_harness.o $(LIB_OBJ) $(LDFLAGS) $(LIBS)
	@echo "Fuzz harness built — run with: ./slermes-fuzz"
