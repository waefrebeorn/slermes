"""twin for agent/auxiliary_client.py:_create_with_progress_once."""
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
    PY_FN = "_create_with_progress_once"
    C_FN = "_create_with_progress_once"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_notify_aux_dispatch", "_aux_progress_active", "_client_streams_internally", "_notify_aux_provider_response")}
        calls = []
        class _Completions:
            def create(self, **kw):
                calls.append(kw)
                return "resp-sentinel"
        client = types.SimpleNamespace(chat=types.SimpleNamespace(completions=_Completions()))
        try:
            for _k in saved:
                if saved.get(_k) is not None:
                    setattr(mod, _k, lambda *a, **kw: None)
            if saved.get("_aux_progress_active") is not None:
                mod._aux_progress_active = lambda: False
            if saved.get("_client_streams_internally") is not None:
                mod._client_streams_internally = lambda c: False
            r = self._fn(client, {"model": "m"})
            return str(r)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
