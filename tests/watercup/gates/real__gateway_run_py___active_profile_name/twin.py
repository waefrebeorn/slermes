"""twin for gateway/run.py:_active_profile_name."""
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
    PY_FN = "_active_profile_name"
    C_FN = "gw_active_profile_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        import hermes_cli.profiles as _hp
        saved = _hp.get_active_profile_name
        def _get():
            if fx.get("raises"):
                raise RuntimeError("boom")
            return fx.get("name")
        try:
            _hp.get_active_profile_name = _get
            return R._active_profile_name()
        finally:
            _hp.get_active_profile_name = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
