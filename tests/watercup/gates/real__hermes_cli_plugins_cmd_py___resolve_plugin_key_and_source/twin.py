"""twin for hermes_cli/plugins_cmd.py:_resolve_plugin_key_and_source."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "_resolve_plugin_key_and_source"
    C_FN = "_resolve_plugin_key_and_source"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_find_plugin_entry", None)
        try:
            if saved is not None:
                mod._find_plugin_entry = lambda name: None
            r = self._fn(fx.get("name") or "nope")
            return "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod._find_plugin_entry = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
