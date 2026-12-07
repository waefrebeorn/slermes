"""twin for gateway/run.py:_slack_ignored_channels_from_gateway_config."""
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
    PY_FN = "_slack_ignored_channels_from_gateway_config"
    C_FN = "*gw_slack_ignored_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import gateway.platforms._shared as _shared
        from gateway.config import Platform as _Platform
        adapter = None
        if fx.get("via_adapter"):
            adapter = types.SimpleNamespace(config=types.SimpleNamespace(extra={"ignored_channels": fx.get("raw")}))
        pcfg = types.SimpleNamespace(extra={"ignored_channels": fx.get("raw")}) if fx.get("via_config") else None
        config = types.SimpleNamespace(platforms={_Platform.SLACK: pcfg} if pcfg is not None else {})
        saved_gate = _shared.platform_gate_env
        try:
            _shared.platform_gate_env = lambda name: fx.get("env_raw")
            r = self._fn(config, adapter)
            return json.dumps(sorted(r))
        finally:
            _shared.platform_gate_env = saved_gate

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
