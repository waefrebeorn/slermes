"""twin for agent/auxiliary_client.py:_try_payment_fallback."""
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
    PY_FN = "_try_payment_fallback"
    C_FN = "_try_payment_fallback"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_normalize_main_runtime", "_read_main_provider", "_discovery_chain_allowed")}
        try:
            if saved.get("_normalize_main_runtime") is not None:
                mod._normalize_main_runtime = lambda rt: {}
            if saved.get("_read_main_provider") is not None:
                mod._read_main_provider = lambda: "auto"
            if saved.get("_discovery_chain_allowed") is not None:
                mod._discovery_chain_allowed = lambda provider, task: False
            client, model, label = self._fn("openai", task="compression")
            return "%s|%s|%s" % (client, model, label)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
