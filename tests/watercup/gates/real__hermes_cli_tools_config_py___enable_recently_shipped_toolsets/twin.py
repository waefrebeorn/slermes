"""twin for hermes_cli/tools_config.py:_enable_recently_shipped_toolsets."""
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
    PY_FN = "_enable_recently_shipped_toolsets"
    C_FN = "_enable_recently_shipped_toolsets"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub_ts = types.ModuleType("toolsets")
        stub_ts.resolve_toolset = lambda name: set()
        saved_ts = sys.modules.get("toolsets")
        saved_allowed = getattr(mod, "_toolset_allowed_for_platform", None)
        enabled = set()
        try:
            sys.modules["toolsets"] = stub_ts
            if saved_allowed is not None:
                mod._toolset_allowed_for_platform = lambda ts_key, platform: False
            r = self._fn(enabled, {}, fx.get("platform") or "cli")
            return "count:%d" % len(enabled)
        finally:
            if saved_ts is None:
                sys.modules.pop("toolsets", None)
            else:
                sys.modules["toolsets"] = saved_ts
            if saved_allowed is not None:
                mod._toolset_allowed_for_platform = saved_allowed

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
