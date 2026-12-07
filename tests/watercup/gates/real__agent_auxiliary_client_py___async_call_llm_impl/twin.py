"""twin for agent/auxiliary_client.py:_async_call_llm_impl."""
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
    PY_FN = "_async_call_llm_impl"
    C_FN = "_async_call_llm_impl"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_plan_aux_call", None)
        def _boom(*a, **kw):
            raise RuntimeError("no provider")
        try:
            if saved is not None:
                mod._plan_aux_call = _boom
            import asyncio as _aio
            try:
                _aio.run(self._fn(task="compression", messages=[]))
                return "returned"
            except RuntimeError:
                return "raise:RuntimeError"
        finally:
            if saved is not None:
                mod._plan_aux_call = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
