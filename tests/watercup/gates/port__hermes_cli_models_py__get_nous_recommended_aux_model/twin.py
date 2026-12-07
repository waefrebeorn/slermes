"""twin for hermes_cli/models.py:get_nous_recommended_aux_model."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "get_nous_recommended_aux_model"
    C_FN = "get_nous_recommended_aux_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_fetch = getattr(mod, "fetch_nous_recommended_models", None)
        saved_url = getattr(mod, "_resolve_nous_portal_url", None)
        try:
            if saved_fetch is not None:
                mod.fetch_nous_recommended_models = lambda base="", force_refresh=False: fx.get("payload") or {"freeRecommendedModels": ["mf"]}
            if saved_url is not None:
                mod._resolve_nous_portal_url = lambda: "https://portal.example"
            return str(self._fn(free_tier=True))
        finally:
            if saved_fetch is not None:
                mod.fetch_nous_recommended_models = saved_fetch
            if saved_url is not None:
                mod._resolve_nous_portal_url = saved_url

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
