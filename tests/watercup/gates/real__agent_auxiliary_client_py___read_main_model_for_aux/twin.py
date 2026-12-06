"""twin for agent/auxiliary_client.py:_read_main_model_for_aux."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_read_main_model_for_aux"
    C_FN = "*auxc_read_main_model_for_aux_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_model = getattr(mod, "_read_main_model", None)
        saved_prov = getattr(mod, "_read_main_provider", None)
        saved_agg = getattr(mod, "_resolve_moa_aggregator", None)
        try:
            if saved_model is not None:
                mod._read_main_model = lambda: fx.get("m") or ""
            if saved_prov is not None:
                mod._read_main_provider = lambda: fx.get("p") or ""
            if saved_agg is not None:
                mod._resolve_moa_aggregator = lambda mdl: (fx.get("aggp") or "", fx.get("agg"))
            return self._fn()
        finally:
            if saved_model is not None:
                mod._read_main_model = saved_model
            if saved_prov is not None:
                mod._read_main_provider = saved_prov
            if saved_agg is not None:
                mod._resolve_moa_aggregator = saved_agg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
