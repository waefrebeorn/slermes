"""twin for hermes_cli/loops.py:_loops_config."""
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
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "_loops_config"
    C_FN = "_loops_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        cfg_mod = None
        try:
            import hermes_cli.config as _cfg
            cfg_mod = _cfg
            saved = getattr(_cfg, "load_config", None)
            if saved is not None:
                _cfg.load_config = lambda: {}
        except Exception:
            pass
        try:
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if cfg_mod is not None and saved is not None:
                cfg_mod.load_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
