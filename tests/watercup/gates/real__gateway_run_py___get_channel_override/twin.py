"""twin for gateway/run.py:_get_channel_override."""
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
    PY_FN = "_get_channel_override"
    C_FN = "gw_channel_override_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform as _Platform
        ovs = {}
        for k, v in (fx.get("overrides") or {}).items():
            ovs[k] = types.SimpleNamespace(**v) if isinstance(v, dict) else v
        pcfg = types.SimpleNamespace(channel_overrides=ovs)
        config = types.SimpleNamespace(platforms={_Platform.TELEGRAM: pcfg})
        r = self._fn(config, _Platform.TELEGRAM, fx.get("chat_id") or "", thread_id=fx.get("thread_id"), parent_id=fx.get("parent_id"))
        if r is None:
            return "none"
        if isinstance(r, dict):
            return json.dumps(r)
        return json.dumps(vars(r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
