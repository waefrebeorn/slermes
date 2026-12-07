"""twin for hermes_cli/models.py:union_with_portal_paid_recommendations."""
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
    PY_FN = "union_with_portal_paid_recommendations"
    C_FN = "union_with_portal_paid_recommendations"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_fetch = getattr(mod, "fetch_nous_recommended_models", None)
        try:
            if saved_fetch is not None:
                mod.fetch_nous_recommended_models = lambda *a, **kw: fx.get("payload") or {"paidRecommendedModels": ["mp"]}
            r = self._fn(fx.get("curated") or ["m1"], fx.get("pricing") or {})
            ids = r[0] if isinstance(r, tuple) else r
            return ",".join(str(x) for x in ids)
        finally:
            if saved_fetch is not None:
                mod.fetch_nous_recommended_models = saved_fetch

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
