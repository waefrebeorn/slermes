"""twin for agent/auxiliary_client.py:_effective_aux_timeout."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_effective_aux_timeout"
    C_FN = "auxc_effective_aux_timeout_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._get_task_timeout
        def _fake(task, default=30.0):
            cfg = fx.get("task_cfg") or {}
            raw = cfg.get("timeout") if isinstance(cfg, dict) else None
            try:
                return float(raw) if raw is not None else default
            except Exception:
                return default
        try:
            mod._get_task_timeout = _fake
            return "%g" % self._fn(fx.get("task"), fx.get("explicit"))
        finally:
            mod._get_task_timeout = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
