"""twin for hermes_cli/tools_config.py:_checklist_toolset_keys."""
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
    PY_FN = "_checklist_toolset_keys"
    C_FN = "_checklist_toolset_keys"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_get_effective_configurable_toolsets", None)
        try:
            if saved is not None:
                mod._get_effective_configurable_toolsets = lambda: []
            r = self._fn(fx.get("platform") or "cli")
            return "count:%d" % len(r) if isinstance(r, (set, frozenset, list)) else str(r)
        finally:
            if saved is not None:
                mod._get_effective_configurable_toolsets = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
