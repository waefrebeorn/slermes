"""twin for gateway/run.py:_resolve_hermes_bin."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_resolve_hermes_bin"
    C_FN = "gw_resolve_hermes_bin_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import importlib.util as _ilu
        import shutil as _sh
        saved_spec = _ilu.find_spec
        saved_which = _sh.which
        saved_exe = sys.executable
        try:
            _ilu.find_spec = (lambda name: object()) if fx.get("spec") else (lambda name: None)
            _sh.which = (lambda name: fx.get("which_str")) if fx.get("which") else (lambda name: None)
            sys.executable = fx.get("exe") or saved_exe
            r = self._fn()
            return "none" if r is None else "|".join(r)
        finally:
            _ilu.find_spec = saved_spec
            _sh.which = saved_which
            sys.executable = saved_exe

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
