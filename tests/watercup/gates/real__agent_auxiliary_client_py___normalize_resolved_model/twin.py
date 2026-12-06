"""twin for agent/auxiliary_client.py:_normalize_resolved_model."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_normalize_resolved_model"
    C_FN = "*auxc_normalize_resolved_model_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.model_normalize as _mn
        saved = _mn.normalize_model_for_provider
        try:
            if fx.get("normalized") is False:
                def _boom(a, b):
                    raise RuntimeError("boom")
                _mn.normalize_model_for_provider = _boom
            elif isinstance(fx.get("normalized"), str):
                _mn.normalize_model_for_provider = lambda a, b: fx["normalized"]
            return self._fn(fx.get("m"), fx.get("p") or "") or "none"
        finally:
            _mn.normalize_model_for_provider = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
