"""twin for gateway/run.py:_run_in_executor_with_context."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_run_in_executor_with_context"
    C_FN = "gw_await_thread_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import concurrent.futures as _cf
        import contextvars as _cv
        mod = self._mod
        var = _cv.ContextVar("wc_probe", default="unset")
        R = object.__new__(mod.GatewayRunner)
        ex = _cf.ThreadPoolExecutor(max_workers=1)
        R._get_executor = lambda: ex
        seen = []
        def _func():
            seen.append(var.get())
            return fx.get("result")
        var.set(fx.get("ctx") or "")
        try:
            r = _aio.run(R._run_in_executor_with_context(_func))
            return "%s|%s" % (r, seen[0] if seen else "unseen")
        finally:
            ex.shutdown(wait=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
