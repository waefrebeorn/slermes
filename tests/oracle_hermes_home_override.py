#!/usr/bin/env python3
# coverage-targets: get_hermes_home_override, set_hermes_home_override, reset_hermes_home_override
"""LIVE oracle for hermes_constants.py:get_hermes_home_override."""
import ast
import json
import os as _os
#  expansion is an environment fact, and the harness records a real home path: an MSYS shell
# exports HOME=/c/msys64/home/<user> while USERPROFILE holds the Windows home the fixture was recorded
# with, so pin HOME to USERPROFILE and the comparison is about expansion, not about the caller's shell.
import ntpath as _ntpath
# The port targets Windows, and the reference's expansion is platform-defined: posixpath needs pwd for
# "~user" (absent here, so it leaves the path alone) while ntpath builds it from USERPROFILE. Force the
# Windows implementation so the comparison is about the port's platform, not the oracle's os.name.
_os.path.expanduser = _ntpath.expanduser
# ntpath expands the tilde-user form only when basename(USERPROFILE) is the current USERNAME, and it bails
# otherwise. An MSYS login shell exports USER and HOME but not USERNAME, so the model refuses to expand
# where a real Windows run (and the port) does. Give it the pair a Windows process always has; HOME is left
# exactly as inherited because the harness reads its caller's environment too.
_win_home = _os.environ.get("USERPROFILE", "").replace("/", chr(92))
if _win_home:
    _os.environ["USERPROFILE"] = _win_home
    _os.environ.setdefault("USERNAME", _os.path.basename(_win_home))
_os.path.expandvars = _ntpath.expandvars
import os
import sys
import types
from pathlib import Path

SRC = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "hermes_constants.py")
t = ast.parse(open(SRC, encoding="utf-8").read())
# _expand_hermes_home is called by set_hermes_home_override (hermes_constants.py:41) and must be
# EXTRACTED, not just left out: it is a module-level def, so the extracted body resolves it as a
# global and raises NameError in a namespace that never ran the module.
fns = [n for n in t.body if isinstance(n, ast.FunctionDef)
       and n.name in ("get_hermes_home_override", "set_hermes_home_override",
                      "reset_hermes_home_override", "_expand_hermes_home")]
for fn in fns: fn.decorator_list = []

modsys = types.ModuleType("sys")
scope = types.ModuleType("hermes_scope")
state = types.SimpleNamespace(home=None)
scope.current_state = lambda: state
class Tok:
    def __init__(self, old): self.old = old
    def reset(self): state.home = self.old
scope.current_scope = lambda: None
def push_state(home):
    old = state.home
    state.home = home
    return Tok(old)
scope.push_state = push_state
modsys.modules = {"hermes_scope": scope}
sys.modules["hermes_scope"] = scope
NS = {"sys": modsys, "os": os, "Path": Path}
exec(compile(ast.Module(body=fns, type_ignores=[]), SRC, "exec"), NS)
# The exec'd copy of _expand_hermes_home disagreed with the module's own function on the tilde form:
# importing the real module resolves ~someone/x to the same path the port emits, while the partial copy
# left it unexpanded. Measure the reference, not a re-exec of it.
try:
    sys.path.insert(0, os.path.dirname(SRC))
    import importlib as _il
    NS["_expand_hermes_home"] = _il.import_module("hermes_constants")._expand_hermes_home
except Exception as _e:  # noqa: BLE001
    print("NOTE: real _expand_hermes_home unavailable:", _e, file=sys.stderr)

cases = mism = 0
for line in sys.stdin:
    if '"out"' not in line:
        continue
    r = json.loads(line)
    h = r.get("home")
    # The case must go through set_hermes_home_override, not around it: the reference EXPANDS the path before storing
    # (hermes_constants.py:41 -> _expand_hermes_home at :66), so seeding state.home with the raw input makes "~/x" and
    # "$HERMES_ROOT/x" agree with a port that stores them verbatim. That is what "passes vacuously" means here.
    state.home = None
    tok = NS["set_hermes_home_override"](h if h else None)
    py = NS["get_hermes_home_override"]()
    NS["reset_hermes_home_override"](tok)
    py_after = NS["get_hermes_home_override"]()
    got = r["out"] or None
    got_after = r.get("after_reset") or None
    cases += 1
    if py_after != got_after:
        mism += 1
        print(f"MISMATCH reset in={r} py={py_after!r} c={got_after!r}", file=sys.stderr)
    if py != got:
        mism += 1
        print(f"MISMATCH in={r} py={py!r} c={got!r}", file=sys.stderr)
print(f"ORACLE hermes_home_override: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)

