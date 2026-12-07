"""twin for gateway/run.py:_resolve_gateway_model."""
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
    PY_FN = "_resolve_gateway_model"
    C_FN = "gw_resolve_model_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.anon_auth as _aa
        saved_load = mod._load_gateway_config
        saved_trial = _aa.trial_model
        try:
            mod._load_gateway_config = lambda: fx.get("cfg") or {}
            _aa.trial_model = (lambda: fx.get("trial")) if fx.get("trial_present") else (lambda: None)
            r = self._fn(fx.get("cfg"))
            return "None" if r is None else r
        finally:
            mod._load_gateway_config = saved_load
            _aa.trial_model = saved_trial

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
