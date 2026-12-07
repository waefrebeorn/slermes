"""twin for agent/auxiliary_client.py:get_text_auxiliary_client."""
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
    PY_FN = "get_text_auxiliary_client"
    C_FN = "get_text_auxiliary_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_resolve_task_provider_model", "resolve_provider_client")}
        try:
            if saved.get("_resolve_task_provider_model") is not None:
                mod._resolve_task_provider_model = lambda task: ("nous", "m1", "https://x.example", "k1", "chat")
            if saved.get("resolve_provider_client") is not None:
                mod.resolve_provider_client = lambda provider, model=None, explicit_base_url=None, explicit_api_key=None, api_mode=None, main_runtime=None: ("client-sentinel", model)
            client, model = self._fn(fx.get("task") or "compression")
            return "%s|%s" % (client, model)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
