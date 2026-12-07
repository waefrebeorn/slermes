"""twin for gateway/run.py:_resolve_profile_home_for_source."""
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
    PY_FN = "_resolve_profile_home_for_source"
    C_FN = "gw_config_home_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.run_profile_home as _rph
        saved = _rph.resolve_profile_home_for_source
        R = object.__new__(mod.GatewayRunner)
        try:
            _rph.resolve_profile_home_for_source = lambda runner, source: Path(fx.get("resolved") or "")
            return str(R._resolve_profile_home_for_source(types.SimpleNamespace(tag=fx.get("tag")))).replace("\\", "/")
        finally:
            _rph.resolve_profile_home_for_source = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
