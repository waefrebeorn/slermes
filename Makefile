# ── Slermes Makefile ────────────────────────────────────────────────
# Top-level entry point. Build configuration is modularized under build/*.mk
#
# Quick start:
#   make -j$$(nproc)          # build everything (phase5)
#   make -j$$(nproc) clean    # clean build artifacts
#   make install             # install to /usr/local
#   make test                # run test suite
#   make help                # show all targets
#
# NOTE: .DEFAULT_GOAL is pinned to `all` below. Without it, the first rule in
# the first included .mk file (a single SQLite3 object rule) becomes the
# default, so a bare `make` builds ONE object and reports "up to date" --
# which silently validates nothing.

# ── Load modular build system ───────────────────────────────────────
include build/python.mk
include build/guard.mk
include build/config.mk
include build/libs-config.mk
include build/objects.mk
include build/rules.mk
include build/targets.mk
include build/test.mk
include build/install.mk
include build/dist.mk
include build/dev.mk
include build/plugins.mk
include build/clean.mk

# ── Pin the default goal (must come after all includes) ─────────────
.DEFAULT_GOAL := all

# ── Legacy alias / backward compatibility ───────────────────────────

.PHONY: help parity parity-walkway watercup-index watercup-gates gate-evidence

help:
	@echo "Slermes Build System -- modular Makefile"
	@echo ""
	@echo "BUILD TARGETS:"
	@echo "  all (default)     Build Phase 5 (full slermes binary)"
	@echo "  phase{1..5}       Build incrementally by phase"
	@echo "  slermes            Link the main binary (same as 'all')"
	@echo "  tui               Build with ncurses full-screen TUI"
	@echo "  desktop           Build legacy ncurses desktop app"
	@echo "  desktop-gui       Build SDL2-based GUI desktop app"
	@echo "  web_server        Build standalone web/dashboard server (API integration tests)"
	@echo "  static            Build fully static binary"
	@echo "  fuzz              Build fuzz test harness"
	@echo "  libs              Build all standalone .a libraries"
	@echo ""
	@echo "PARITY TARGETS:"
	@echo "  make parity        # fail-closed live scan -> refresh all parity docs"
	@echo "  make parity-walkway # legacy alias for 'make parity'"
	@echo ""
	@echo "TEST & QUALITY TARGETS:"
	@echo "  test              Run the test suite (needs slermes)"
	@echo "  test-libs         Test each standalone library"
	@echo "  check             Lint + build + test suite"
	@echo "  asan              Build with AddressSanitizer"
	@echo "  asan-test         ASan build + run tests under ASan"
	@echo "  valgrind          Run valgrind leak check on --help"
	@echo "  coverage          Build with gcov, run tests, generate HTML report"
	@echo "  coverage-gate     Coverage check with threshold (COVERAGE_THRESHOLD=%)"
	@echo "  perf-gate         Check binary size & startup time vs baseline"
	@echo ""
	@echo "INSTALL & DISTRIBUTION:"
	@echo "  install           Install to PREFIX (/usr/local)"
	@echo "  uninstall         Remove installed binary (FORCE=1 for config too)"
	@echo "  dist-docker       Build Docker image"
	@echo "  dist-appimage     Build AppImage"
	@echo "  dist-nsis         Build Windows NSIS installer"
	@echo "  dist-nix          Build Nix derivation"
	@echo ""
	@echo "DEVELOPER TARGETS:"
	@echo "  docs              Generate Doxygen API docs"
	@echo "  static-analysis   Run cppcheck on src/"
	@echo "  upstream-sync     Show new Python changes from upstream"
	@echo "  upstream-merge    Fetch + merge upstream + generate stubs"
	@echo "  digest            Run local diff digest"
	@echo "  python-deps       Install Python bridge dependencies"
	@echo "  release           Run release script"
	@echo "  clean             Remove all build artifacts"
	@echo ""
	@echo "VARIABLES:"
	@echo "  CC                C compiler (auto: clang/gcc)"
	@echo "  CXX               C++ compiler (auto: clang++/g++)"
	@echo "  CFLAGS_EXTRA      Append extra C flags"
	@echo "  PREFIX            Install prefix (default: /usr/local)"
	@echo "  DESTDIR           Staging directory for install"
	@echo ""
	@echo "EXAMPLES:"
	@echo "  make -j$$$$(nproc)                       # full parallel build"
	@echo "  make test PREFIX=~/.local               # test + custom prefix"
	@echo "  make clean all CC=clang                 # clean build with clang"
	@echo "  make asan-test COVERAGE_THRESHOLD=10.0  # asan + 10%% coverage gate"

# ── Unified, programmatic parity workflow ──────────────────────────
# The single entry point that wires the scanner (scan) + trace-cup oracle
# (watercup) + walkway generator (walkway) into ONE fail-closed pipeline.
# Every count, sync status and gap list in the derived docs is computed
# live — nothing is hand-typed. Run `make parity-full` for the full pipeline.
parity-full:
	@$(PYTHON) scripts/run_parity_workflow.py

# The evidence ratchet on its own: gate count is not parity, this counts gates
# that can discriminate and fails when that number drops.
gate-evidence:
	@$(PYTHON) tests/check_gate_evidence.py

# Refreshes walkway docs only (assumes scan + watercup already run).
parity-walkway: parity

# Legacy alias for backward compatibility.
parity: parity-full

# ── Organization parity: every Python module needs a canonical C home. ──
org-parity:
	@$(PYTHON) scripts/org_parity_scan.py

# Rank REAL_GAP modules by closure value (pure-leaf ratio + oracle + size).
# Use this to pick the next module to port — highest score = best first.
gap-triage:
	@$(PYTHON) scripts/gap_triage.py --top 25

# ── Workflow guard: no NEW dead PoP credit ───────────────────────────
# A PoP-tagged port with only static functions and no external entry cannot
# execute — wiring its object raises the scanner count without touching the
# binary. Baseline holds the 283 inherited dead files; the gate fails on any
# NEW one. Triage the baseline to zero, then drop --baseline to make it absolute.
check-dead-ports:
	@$(PYTHON) tests/check_dead_ports.py --baseline docs/dev/dead-ports-baseline.json --fail-on-wired-dead

# The pre-dispatch / pre-commit check. Run this BEFORE choosing work or
# wiring an object: reality scoreboard first, dead-credit guard second,
# build health third. Never pick the next port from the scanner count alone.
# Run every workflow this repo claims to have and report which are broken. Fast set by default;
# `make workflow-audit FULL=1` adds the slow ones (build, test, parity, static-analysis).
REPO := $(patsubst %/,%,$(dir $(realpath $(firstword $(MAKEFILE_LIST)))))
workflow-audit:
	@$(PYTHON) "$(REPO)/tests/workflow_audit.py" --repo "$(REPO)" $(if $(FULL),--all,)

workflow-check:
	@. build/winlibs-env.sh && $(PYTHON) scripts/workflow_check.py --only parity,dead,health
workflow-check-evidence:
	@. build/winlibs-env.sh && $(PYTHON) scripts/workflow_check.py --only evidence
workflow-check-all:
	@. build/winlibs-env.sh && $(PYTHON) scripts/workflow_check.py

# ── Watercup: self-describing verification, any OS ─────────────────────
# The C modules self-refer via /* PoP: c_fn @ py_module:py_fn */ tags.
# watercup-index derives the symbol/signature index from THIS tree at
# build time (relative posix paths, no machine artifacts); watercup-gates
# regenerates harnesses+twins against it. Twins are thin: they refer to
# tests/watercup/watercup_twin_runtime.py, which resolves the live quarry
# by the rules in watercup_paths.py (env / config / git / sibling search).
watercup-index:
	@$(PYTHON) scripts/build_watercup_index.py

# Native wave sweep (C11). The ledger grades each area through a CPython interpreter, and that start-up is nearly the
# whole cost of a warm sweep (~0.10 s of ~0.13 s/area). sweep.c replays a recorded expectation instead -- keyed on the
# harness binary, the oracle source and the fixture, the same content-key model Bazel uses for cached test results --
# and defers any area whose key moved to the Python ledger. Record once, then sweep natively.
wc-sweep-build:
	@mkdir -p .testbin && $(CC) -std=c11 -O2 -Wall -o .testbin/sweep.exe tests/watercup/sweep.c

wc-record:
	@$(PYTHON) tests/watercup/record_expected.py --jobs 8

wc-sweep: wc-sweep-build
	@./.testbin/sweep.exe --jobs 8

# Parallel gate sweep. Each shard gets its OWN build tree: shards sharing tests/watercup/build race
# on object files (one deletes what another is linking), and the resulting failures read as port
# divergences. Usage: make wc-fleet SHARDS=8 GATES="--classification PORTED"
wc-fleet:
	@shards=$${SHARDS:-8}; i=0; pids=""; \
	while [ $$i -lt $$shards ]; do \
	    WATERCUP_BUILD_DIR=build/shard$$i $(PYTHON) tests/watercup/wc_run.py --shard $$((i+1))/$$shards $(GATES) \
	        > build/shard$$i.log 2>&1 & pids="$$pids $$!"; i=$$((i+1)); \
	done; \
	rc=0; for p in $$pids; do wait $$p || rc=1; done; \
	echo "fleet: $$shards shard(s); logs in build/shard*.log"; exit $$rc

watercup-gates: watercup-index
	@$(PYTHON) tests/watercup/fix_all_gates.py

# Rebase/PoP commit path: after pulling fresh Python from upstream
# (git checkout upstream/main -- agent tools gateway cli.py slermes_cli cron),
# reset the drift baseline so future `make parity` reports drift vs the new
# upstream. Without this, upstream additions show as permanent NEW_GAP.
parity-baseline:
	@$(PYTHON) tests/slermes_parity_battleground.py --update-baseline

# Find future gaps: diff what slermes currently ports against the LATEST
# upstream. Emits the actionable list of features upstream added that slermes
# has not ported yet. Output: tests/.parity_drift_report.json
parity-rebase-drift:
	@$(PYTHON) tests/slermes_parity_battleground.py --rebase-drift

# Legacy alias / backward compatibility ───────────────────────────
parity-walkway: parity
# Dependency files produced by -MMD above. `-include` ignores the ones that do not exist yet, and -MP keeps a deleted
# header from becoming "No rule to make target" the next time something includes it. Without this line the -MMD files
# are written and never read, which is worse than not emitting them at all: it looks like tracking.
-include $(shell find src lib -name '*.d' 2>/dev/null)
