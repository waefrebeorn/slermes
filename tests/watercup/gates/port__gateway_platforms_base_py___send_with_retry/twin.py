"""twin for gateway/platforms/base.py:_send_with_retry."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_send_with_retry"
    C_FN = "gw_send_retry_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import contextlib as _cl
        import random as _rand
        mod = self._mod
        class _Sub(mod.BasePlatformAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        R = object.__new__(_Sub)
        from gateway.config import Platform as _Platform
        R.platform = _Platform.DISCORD
        outs = list(fx.get("outcomes") or [])
        delays = []
        async def _send(chat_id="", content="", reply_to=None, metadata=None, **kw):
            o = outs.pop(0) if outs else {"success": True}
            return types.SimpleNamespace(success=bool(o.get("success")), retryable=bool(o.get("retryable")), retry_after=o.get("retry_after"), error=o.get("error") or "")
        R.send = _send
        R._send_retry_is_final = lambda result: bool(fx.get("is_final_seq", []).pop(0)) if fx.get("is_final_seq") else False
        R._is_rate_limited_error = lambda e: bool(fx.get("rate_seq", []).pop(0)) if fx.get("rate_seq") else False
        R._is_retryable_error = lambda e: bool(fx.get("retryable_seq", []).pop(0)) if fx.get("retryable_seq") else False
        R._is_partial_delivery = lambda result: bool(fx.get("partial_seq", []).pop(0)) if fx.get("partial_seq") else False
        async def _resume(*a, **kw):
            return None
        R._resume_partial_send = _resume
        async def _plain(chat_id, content, *, reply_to=None, metadata=None):
            return types.SimpleNamespace(success=bool(fx.get("fallback_success")), retryable=False, retry_after=None, error="fb")
        R._send_plain_fallback = _plain
        async def _try_file(*a, **kw):
            return (False, None)
        async def _sleep(d):
            delays.append(d)
        saved = (mod.try_reply_file, mod.reply_file_off, _aio.sleep, _rand.uniform)
        try:
            mod.try_reply_file = _try_file
            mod.reply_file_off = lambda: _cl.nullcontext()
            _aio.sleep = _sleep
            _rand.uniform = lambda a, b: fx.get("jitter") or 0.0
            r = _aio.run(R._send_with_retry("c1", "hello", max_retries=int(fx.get("max_retries") or 2), base_delay=float(fx.get("base_delay") or 2.0)))
            kind = "success" if r.success else "fail"
            attempts = max(0, len(delays))
            return "%s|attempts=%d|delays=%s" % (kind, attempts, ",".join("%g" % d for d in delays))
        finally:
            (mod.try_reply_file, mod.reply_file_off, _aio.sleep, _rand.uniform) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
