"""twin for agent/tool_executor.py:_image_generate_parallel_limit."""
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
    PY_MODULE = "agent/tool_executor.py"
    PY_FN = "_image_generate_parallel_limit"
    C_FN = "_image_generate_parallel_limit"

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
            return str(r)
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
