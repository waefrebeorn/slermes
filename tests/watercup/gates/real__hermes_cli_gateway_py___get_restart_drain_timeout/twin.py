"""twin for hermes_cli/gateway.py:_get_restart_drain_timeout."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_get_restart_drain_timeout"
    C_FN = "_get_restart_drain_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_env = _os.environ.get("HERMES_RESTART_DRAIN_TIMEOUT")
        saved_cfg = mod.read_raw_config
        try:
            if fx.get("env_raw"):
                _os.environ["HERMES_RESTART_DRAIN_TIMEOUT"] = fx.get("env_raw")
            else:
                _os.environ.pop("HERMES_RESTART_DRAIN_TIMEOUT", None)
            mod.read_raw_config = lambda: {"agent": {"restart_drain_timeout": fx.get("cfg_raw")}}
            r = self._fn()
            return str(r)
        finally:
            if saved_env is None:
                _os.environ.pop("HERMES_RESTART_DRAIN_TIMEOUT", None)
            else:
                _os.environ["HERMES_RESTART_DRAIN_TIMEOUT"] = saved_env
            mod.read_raw_config = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
