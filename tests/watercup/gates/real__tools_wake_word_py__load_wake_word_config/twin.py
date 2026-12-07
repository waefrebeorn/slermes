"""twin for speech/wake_word/listener.py:load_wake_word_config."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/wake_word/listener.py"
    PY_FN = "load_wake_word_config"
    C_FN = "load_wake_word_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.config")
        stub.load_config = lambda: fx.get("config") or {"wake_word": {"enabled": True}}
        saved_cfg = sys.modules.get("hermes_cli.config")
        had_fn = saved_cfg is not None and hasattr(saved_cfg, "load_config")
        saved_fn = getattr(saved_cfg, "load_config", None) if had_fn else None
        try:
            if saved_cfg is None:
                sys.modules["hermes_cli.config"] = stub
            elif had_fn:
                saved_cfg.load_config = stub.load_config
            r = self._fn()
            return str(r.get("enabled")) if isinstance(r, dict) else str(r)
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            elif had_fn:
                saved_cfg.load_config = saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
