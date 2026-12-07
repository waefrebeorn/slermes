"""twin for hermes_cli/models.py:_save_provider_models_cache."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_save_provider_models_cache"
    C_FN = "_save_provider_models_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        calls = []
        saved_path = getattr(mod, "_provider_models_cache_path", None)
        saved_write = getattr(mod, "_write_json_cache", None)
        try:
            if saved_path is not None:
                mod._provider_models_cache_path = lambda: td / "cache.json"
            if saved_write is not None:
                mod._write_json_cache = lambda path, data, indent=None: calls.append((str(path), data))
            self._fn(fx.get("data") or {"k": 1})
            return "written" if calls else "silent"
        finally:
            if saved_path is not None:
                mod._provider_models_cache_path = saved_path
            if saved_write is not None:
                mod._write_json_cache = saved_write

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
