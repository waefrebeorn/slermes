"""twin for agent/relay_runtime.py:_configured_plugin_inputs."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "_configured_plugin_inputs"
    C_FN = "_configured_plugin_inputs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_exp = getattr(mod, "_explicit_plugins_toml", None)
        saved_legacy = getattr(mod, "configured_legacy_relay_env_vars", None)
        try:
            if saved_exp is not None:
                mod._explicit_plugins_toml = lambda: None
            if saved_legacy is not None:
                mod.configured_legacy_relay_env_vars = lambda env: []
            r = self._fn()
            return "None" if r is None else "value"
        finally:
            if saved_exp is not None:
                mod._explicit_plugins_toml = saved_exp
            if saved_legacy is not None:
                mod.configured_legacy_relay_env_vars = saved_legacy

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
