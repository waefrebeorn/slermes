"""twin for gateway/relay/adapter.py:wait_for_auto_thread_info."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "wait_for_auto_thread_info"
    C_FN = "wait_for_auto_thread_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._auto_thread_by_chat = {fx.get("chat_id") or "c1": tuple(fx["info"])} if fx.get("info") else {}
        R._auto_thread_waiters = {}
        r = _asyncio.run(R.wait_for_auto_thread_info(fx.get("chat_id") or "c1", float(fx.get("timeout") or 0.5)))
        return "%s|%s" % (r[0], r[1]) if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
