"""twin for hermes_cli/plugins.py:get_plugin_error_classification."""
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
    PY_FN = "get_plugin_error_classification"
    C_FN = "get_plugin_error_classification"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "invoke_hook", None)
        try:
            if saved is not None:
                mod.invoke_hook = lambda name, **kw: []
            r = self._fn(provider="openai", error_message="boom")
            return "None" if r is None else "value"
        finally:
            if saved is not None:
                mod.invoke_hook = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
