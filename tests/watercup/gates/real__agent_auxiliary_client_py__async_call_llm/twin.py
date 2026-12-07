"""twin for agent/auxiliary_client.py:async_call_llm."""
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
    PY_FN = "async_call_llm"
    C_FN = "async_call_llm"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        saved = {k: getattr(mod, k, None) for k in ("_acquire_async_aux_semaphore", "scoped_runtime_main", "_async_call_llm_impl")}
        try:
            if saved.get("_acquire_async_aux_semaphore") is not None:
                mod._acquire_async_aux_semaphore = lambda task: None
            if saved.get("scoped_runtime_main") is not None:
                mod.scoped_runtime_main = lambda rt: _cl.nullcontext()
            if saved.get("_async_call_llm_impl") is not None:
                async def _impl(**kw):
                    return "impl-sentinel"
                mod._async_call_llm_impl = _impl
            import asyncio as _aio
            r = _aio.run(self._fn(task="compression", messages=[]))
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
