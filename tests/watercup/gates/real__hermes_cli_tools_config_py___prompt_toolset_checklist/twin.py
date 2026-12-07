"""twin for hermes_cli/tools_config.py:_prompt_toolset_checklist."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config.py"
    PY_FN = "_prompt_toolset_checklist"
    C_FN = "_prompt_toolset_checklist"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub_ui = types.ModuleType("hermes_cli.curses_ui")
        stub_ui.curses_checklist = lambda *a, **kw: set()
        stub_ts = types.ModuleType("toolsets")
        stub_ts.resolve_toolset = lambda name: set()
        saved_ui = sys.modules.get("hermes_cli.curses_ui")
        saved_ts = sys.modules.get("toolsets")
        saved = {}
        for _n in ("_get_effective_configurable_toolsets", "_estimate_tool_tokens"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        try:
            sys.modules["hermes_cli.curses_ui"] = stub_ui
            sys.modules["toolsets"] = stub_ts
            if "_get_effective_configurable_toolsets" in saved:
                mod._get_effective_configurable_toolsets = lambda: []
            if "_estimate_tool_tokens" in saved:
                mod._estimate_tool_tokens = lambda: {}
            try:
                r = self._fn("CLI", set())
                return "count:%d" % len(r) if isinstance(r, (set, frozenset, list)) else str(r)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_ui is None:
                sys.modules.pop("hermes_cli.curses_ui", None)
            else:
                sys.modules["hermes_cli.curses_ui"] = saved_ui
            if saved_ts is None:
                sys.modules.pop("toolsets", None)
            else:
                sys.modules["toolsets"] = saved_ts
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
