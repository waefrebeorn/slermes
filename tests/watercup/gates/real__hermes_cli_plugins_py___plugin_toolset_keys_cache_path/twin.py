"""twin for hermes_cli/plugins.py:_plugin_toolset_keys_cache_path."""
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
    PY_FN = "_plugin_toolset_keys_cache_path"
    C_FN = "_plugin_toolset_keys_cache_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        mod = self._mod
        saved_home = getattr(mod, "get_hermes_home", None)
        try:
            if saved_home is not None:
                mod.get_hermes_home = lambda: td
            r = self._fn()
            return str(r).replace("\\", "/").replace(str(td).replace("\\", "/"), "TD")
        finally:
            if saved_home is not None:
                mod.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
