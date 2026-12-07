"""twin for gateway/platforms/api_server.py:_drain_session_stream_task_on_disconnect."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_drain_session_stream_task_on_disconnect"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        class _Sub(mod.APIServerAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        R = object.__new__(_Sub)
        events = []
        agent = None
        if fx.get("agent_present"):
            class _Agent:
                def interrupt(self, msg):
                    events.append("interrupt:" + str(msg))
            agent = _Agent()
        R._active_run_agents = {"run1": agent} if agent is not None else {}
        async def _main():
            async def _work():
                await _aio.sleep(0)
                return 1
            task = _aio.ensure_future(_work())
            if fx.get("task_done"):
                await task
            await R._drain_session_stream_task_on_disconnect("run1", task, interrupt_message=fx.get("interrupt_message") or "stop", shield_wait=bool(fx.get("shield_wait")))
            if not task.done():
                task.cancel()
        try:
            _aio.run(_main())
        except BaseException:
            pass
        if events:
            return "interrupted" if fx.get("task_done") else "interrupted|awaited"
        return "noop" if fx.get("task_done") else "cancelled"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
