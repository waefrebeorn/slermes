"""twin for gateway/run.py:_resolve_gateway_display_bool."""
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
    PY_FN = "_resolve_gateway_display_bool"
    C_FN = "gw_display_bool_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import gateway.display_config as _dc
        saved = _dc.resolve_display_setting
        try:
            _dc.resolve_display_setting = lambda cfg, pk, setting, default=False: fx.get("value")
            r = self._fn(fx.get("cfg") or {}, fx.get("platform_key") or "", fx.get("setting") or "", default=bool(fx.get("default")), platform=fx.get("current"), require_platform_override_for=set(fx.get("platform_only") or []))
            return "1" if r else "0"
        finally:
            _dc.resolve_display_setting = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
