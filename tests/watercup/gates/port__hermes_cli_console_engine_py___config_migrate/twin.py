"""twin for hermes_cli/console_engine.py:_config_migrate."""
import contextlib
import io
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
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_config_migrate"
    C_FN = "_config_migrate"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        cfg_mod = None
        try:
            import hermes_cli.config as _cfg
            cfg_mod = _cfg
            saved = getattr(_cfg, "migrate_config", None)
            if saved is not None:
                _cfg.migrate_config = lambda interactive=False, quiet=False: {"warnings": [], "failed_step": None}
        except Exception:
            pass
        _buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(_buf):
                r = self._fn(object(), fx.get("args") or [])
            _out = _buf.getvalue().strip()
            return (_out or str(r))[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if cfg_mod is not None and saved is not None:
                cfg_mod.migrate_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
