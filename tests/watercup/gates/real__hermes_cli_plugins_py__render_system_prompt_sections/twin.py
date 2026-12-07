"""twin for hermes_cli/plugins.py:render_system_prompt_sections."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "render_system_prompt_sections"
    C_FN = "render_system_prompt_sections"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_ensure_plugins_discovered", None)
        try:
            if saved is not None:
                mod._ensure_plugins_discovered = lambda: types.SimpleNamespace(render_system_prompt_sections=lambda info: ["sec1", "sec2"])
            r = self._fn({})
            return ",".join(str(x) for x in r)
        finally:
            if saved is not None:
                mod._ensure_plugins_discovered = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
