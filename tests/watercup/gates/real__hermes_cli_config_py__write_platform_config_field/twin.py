"""twin for hermes_cli/config.py:write_platform_config_field."""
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
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "write_platform_config_field"
    C_FN = "write_platform_config_field"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = getattr(mod, "load_config", None)
        saved_save = getattr(mod, "save_config", None)
        _held = {}
        try:
            if saved_load is not None:
                mod.load_config = lambda: {}
            if saved_save is not None:
                mod.save_config = lambda cfg: _held.update(cfg)
            r = self._fn(fx.get("platform_key") or "telegram", fx.get("field_key") or "k", fx.get("value") or "v")
            return "returned" if r is None else "value"
        finally:
            if saved_load is not None:
                mod.load_config = saved_load
            if saved_save is not None:
                mod.save_config = saved_save

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
