"""twin for tools/read_extract.py:_hosted_ocr_config."""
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
    PY_MODULE = "tools/read_extract.py"
    PY_FN = "_hosted_ocr_config"
    C_FN = "_hosted_ocr_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        scope_mod = None
        try:
            import agent.secret_scope as _scope
            scope_mod = _scope
            saved = getattr(_scope, "get_secret", None)
            if saved is not None:
                _scope.get_secret = lambda name, default=None: None
        except Exception:
            pass
        try:
            r = self._fn()
            return str(r[0]) if isinstance(r, tuple) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if scope_mod is not None and saved is not None:
                scope_mod.get_secret = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
