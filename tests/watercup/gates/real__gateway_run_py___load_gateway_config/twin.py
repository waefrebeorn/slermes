"""twin for gateway/run.py:_load_gateway_config."""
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
    PY_FN = "_load_gateway_config"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.config_effective as _ce
        saved_home = mod._gateway_config_home
        saved_load = _ce.load_user_config_effective
        def _load(path):
            if fx.get("raises"):
                raise RuntimeError("boom")
            return fx.get("cfg") or {}
        try:
            mod._gateway_config_home = lambda: Path(fx.get("home") or "home")
            _ce.load_user_config_effective = _load
            return json.dumps(self._fn())
        finally:
            mod._gateway_config_home = saved_home
            _ce.load_user_config_effective = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
