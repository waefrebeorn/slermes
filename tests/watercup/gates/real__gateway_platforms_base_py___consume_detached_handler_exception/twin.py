"""twin for gateway/platforms/base.py:_consume_detached_handler_exception."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_consume_detached_handler_exception"
    C_FN = "*gw_detached_exc_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        logged = []
        saved = mod.logger.error
        class _Task:
            def cancelled(self):
                return bool(fx.get("cancelled"))
            def exception(self):
                return RuntimeError("boom") if fx.get("has_exc") else None
        try:
            mod.logger.error = lambda *a, **kw: logged.append(1)
            self._fn(_Task())
            return "logged" if logged else "quiet"
        finally:
            mod.logger.error = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
