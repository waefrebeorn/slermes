"""twin for gateway/platforms/base.py:_detect_macos_system_proxy."""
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
    PY_FN = "_detect_macos_system_proxy"
    C_FN = "gw_macos_proxy_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import subprocess as _sp
        import sys as _sys
        import time as _time
        saved = (_sys.platform, _sp.check_output, _time.monotonic, mod._macos_proxy_cache)
        try:
            _sys.platform = "darwin"
            _sp.check_output = lambda *a, **kw: fx.get("scutil") or ""
            _time.monotonic = lambda: 1000.0
            mod._macos_proxy_cache = None
            r = self._fn()
            return r if r else "none"
        finally:
            (_sys.platform, _sp.check_output, _time.monotonic, mod._macos_proxy_cache) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
