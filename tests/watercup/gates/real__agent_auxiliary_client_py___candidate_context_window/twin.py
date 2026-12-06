"""twin for agent/auxiliary_client.py:_candidate_context_window."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_candidate_context_window"
    C_FN = "auxc_candidate_context_window_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.get_model_context_length
        def _fake(model, base_url="", api_key="", provider=""):
            if fx.get("raise"):
                raise RuntimeError("boom")
            return fx.get("ctx")
        try:
            mod.get_model_context_length = _fake
            r = self._fn(fx.get("p") or "prov", fx.get("m") or "model")
            return "none" if r is None else str(r)
        finally:
            mod.get_model_context_length = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
