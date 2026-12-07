"""twin for hermes_cli/tools_config.py:_get_enabled_platforms."""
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
    PY_FN = "_get_enabled_platforms"
    C_FN = "_get_enabled_platforms"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "get_env_value", None)
        try:
            if saved is not None:
                mod.get_env_value = lambda var: ""
            r = self._fn()
            return "%s|%d" % (r[0], len(r)) if isinstance(r, list) and r else "empty"
        finally:
            if saved is not None:
                mod.get_env_value = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
