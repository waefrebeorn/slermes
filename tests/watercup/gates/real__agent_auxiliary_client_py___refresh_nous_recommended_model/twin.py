"""twin for agent/auxiliary_client.py:_refresh_nous_recommended_model."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_refresh_nous_recommended_model"
    C_FN = "auxc_refresh_nous_recommended_model_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.models as _models
        saved = _models.get_nous_recommended_aux_model
        def _fake(vision=False, force_refresh=False):
            if fx.get("raise"):
                raise RuntimeError("boom")
            return fx.get("fresh")
        try:
            _models.get_nous_recommended_aux_model = _fake
            r = self._fn(vision=bool(fx.get("vision")), stale_model=fx.get("stale"))
            return "none" if r is None else r
        finally:
            _models.get_nous_recommended_aux_model = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
