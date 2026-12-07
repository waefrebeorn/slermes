"""twin for agent/auxiliary_client.py:resolve_vision_provider_client."""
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
    PY_FN = "resolve_vision_provider_client"
    C_FN = "resolve_vision_provider_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_normalize_main_runtime", "_resolve_task_provider_model", "_normalize_vision_provider", "resolve_provider_client", "_main_model_supports_vision")}
        try:
            if saved.get("_normalize_main_runtime") is not None:
                mod._normalize_main_runtime = lambda rt: {}
            if saved.get("_resolve_task_provider_model") is not None:
                mod._resolve_task_provider_model = lambda *a: ("auto", None, None, None, None)
            if saved.get("_normalize_vision_provider") is not None:
                mod._normalize_vision_provider = lambda p: p
            if saved.get("resolve_provider_client") is not None:
                mod.resolve_provider_client = lambda *a, **kw: (None, None)
            if saved.get("_main_model_supports_vision") is not None:
                mod._main_model_supports_vision = lambda provider, model: False
            label, client, model = self._fn()
            return "%s|%s|%s" % (label, client, model)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
