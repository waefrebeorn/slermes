"""twin for agent/auxiliary_client.py:_get_provider_chain."""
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
    PY_FN = "_get_provider_chain"
    C_FN = "*auxc_provider_chain_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {n: getattr(mod, n) for n in ("_try_openrouter", "_try_nous", "_try_custom_endpoint", "_resolve_api_key_provider")}
        try:
            for n in saved:
                setattr(mod, n, (lambda nm: (lambda *a, **kw: None))(n))
            chain = self._fn()
            labels = fx.get("names") or []
            out = []
            for i, (label, fn) in enumerate(chain):
                out.append(labels[i] if i < len(labels) else label)
            return ",".join(out)
        finally:
            for n, f in saved.items():
                setattr(mod, n, f)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
