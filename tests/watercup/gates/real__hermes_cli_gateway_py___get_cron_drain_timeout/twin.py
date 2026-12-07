"""twin for hermes_cli/gateway.py:_get_cron_drain_timeout."""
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
    PY_FN = "_get_cron_drain_timeout"
    C_FN = "_get_cron_drain_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._agent_timeout_setting
        seen = {}
        def _fake(env_key, cfg_key, parser):
            seen.update(env_key=env_key, cfg_key=cfg_key, parser=getattr(parser, "__name__", str(parser)))
            return fx.get("result")
        try:
            mod._agent_timeout_setting = _fake
            r = self._fn()
            return "%s|%s|%s|%s" % (seen.get("env_key"), seen.get("cfg_key"), seen.get("parser"), r)
        finally:
            mod._agent_timeout_setting = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
