"""twin for agent/credential_pool.py:_load_config_safe."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_load_config_safe"
    C_FN = "_load_config_safe"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.load_config_readonly = lambda: dict(fx.get("config") or {})
        rp_stub = types.ModuleType("hermes_cli.runtime_provider")
        import contextvars as _cv
        rp_stub._FROZEN_RUNTIME_CONFIG = _cv.ContextVar("frozen", default=None)
        saved_cfg = sys.modules.get("hermes_cli.config")
        saved_rp = sys.modules.get("hermes_cli.runtime_provider")
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            sys.modules["hermes_cli.runtime_provider"] = rp_stub
            r = self._fn()
            return "None" if r is None else ",".join(sorted(str(k) for k in r.keys()))
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg
            if saved_rp is None:
                sys.modules.pop("hermes_cli.runtime_provider", None)
            else:
                sys.modules["hermes_cli.runtime_provider"] = saved_rp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
