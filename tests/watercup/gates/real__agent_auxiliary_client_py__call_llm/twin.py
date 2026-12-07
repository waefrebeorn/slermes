"""twin for agent/auxiliary_client.py:call_llm."""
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
    PY_FN = "call_llm"
    C_FN = "call_llm"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_acquire_sync_aux_semaphore", "_call_llm_impl")}
        try:
            if saved.get("_acquire_sync_aux_semaphore") is not None:
                mod._acquire_sync_aux_semaphore = lambda task: None
            if saved.get("_call_llm_impl") is not None:
                mod._call_llm_impl = lambda *a, **kw: "impl-sentinel"
            r = self._fn(task="compression", messages=[{"role": "user", "content": "x"}])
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
