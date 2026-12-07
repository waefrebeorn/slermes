"""twin for hermes_cli/console_engine.py:_config_path."""
import argparse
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
    PY_FN = "_config_path"
    C_FN = "_config_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        cfg_mod = None
        try:
            import hermes_cli.config as _cfg
            cfg_mod = _cfg
            saved = getattr(_cfg, "get_config_path", None)
            if saved is not None:
                _cfg.get_config_path = lambda: "/cfg/path.yaml"
        except Exception:
            pass
        try:
            r = self._fn(object(), fx.get("args") or [])
            return str(r)[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if cfg_mod is not None and saved is not None:
                cfg_mod.get_config_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
