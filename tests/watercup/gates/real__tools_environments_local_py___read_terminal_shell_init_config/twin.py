"""twin for tools/environments/local.py:_read_terminal_shell_init_config."""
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
    PY_MODULE = "tools/environments/local.py"
    PY_FN = "_read_terminal_shell_init_config"
    C_FN = "_read_terminal_shell_init_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_lc = None
        cfg_mod = None
        try:
            import hermes_cli.config as _cfg
            cfg_mod = _cfg
            saved_lc = getattr(_cfg, "load_config", None)
            if saved_lc is not None:
                _cfg.load_config = lambda: {}
        except Exception:
            pass
        try:
            r = self._fn()
            return "%d|%s" % (len(r[0]), str(r[1])) if isinstance(r, tuple) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if cfg_mod is not None and saved_lc is not None:
                cfg_mod.load_config = saved_lc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
