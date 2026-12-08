"""twin for gateway/run.py:_guard_corrupt_user_config."""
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
    PY_MODULE = "gateway/run.py"
    PY_FN = "_guard_corrupt_user_config"
    C_FN = "_guard_corrupt_user_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        cfg_mod = None
        try:
            import hermes_cli.config as _cfg
            cfg_mod = _cfg
            saved = getattr(_cfg, "require_parseable_user_config", None)
            if saved is not None:
                _cfg.require_parseable_user_config = lambda **kw: None
        except Exception:
            pass
        try:
            r = self._fn()
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if cfg_mod is not None and saved is not None:
                cfg_mod.require_parseable_user_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
