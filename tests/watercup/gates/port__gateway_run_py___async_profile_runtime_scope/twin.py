"""twin for gateway/run.py:_async_profile_runtime_scope."""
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
    PY_FN = "_async_profile_runtime_scope"
    C_FN = "gw_runtime_scope_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import agent.runtime_scope as _rs
        import gateway.run_profile_scope as _rps
        calls = []
        class _Tok:
            def reset(self):
                calls.append("reset")
        saved = (_rs.bind_state, _rs.scope_for_profile, _rps.prepare_profile_runtime_scope)
        async def _run():
            async with self._fn(Path(fx.get("home") or "home")):
                calls.append("inside")
        try:
            _rs.scope_for_profile = lambda home: calls.append("scope") or {"home": str(home)}
            def _bind(scope, secrets=None, hydrate_secrets=True, terminal_policy=None):
                calls.append("bind:hydrate=%d,secrets=%d,terminal=%d" % (1 if hydrate_secrets else 0, 1 if secrets is not None else 0, 1 if terminal_policy is not None else 0))
                return _Tok()
            _rs.bind_state = _bind
            _rps.prepare_profile_runtime_scope = lambda home, a, b: (fx.get("secrets"), fx.get("terminal"))
            _aio.run(_run())
            seq = "|".join(calls)
            return seq.replace("inside|", "")
        finally:
            (_rs.bind_state, _rs.scope_for_profile, _rps.prepare_profile_runtime_scope) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
