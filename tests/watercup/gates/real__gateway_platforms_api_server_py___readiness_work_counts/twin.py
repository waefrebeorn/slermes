"""twin for gateway/platforms/api_server.py:_readiness_work_counts."""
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
    PY_FN = "_readiness_work_counts"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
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
        R._run_statuses = {str(i): {"status": s} for i, s in enumerate(fx.get("statuses") or [])}
        reg_stub = types.ModuleType("tools.process_registry")
        reg_stub.process_registry = types.SimpleNamespace(completion_queue=types.SimpleNamespace(qsize=lambda: int(fx.get("queue_depth") or 0)))
        bg_stub = types.ModuleType("agent.subagents.background")
        bg_stub.active_count = lambda: int(fx.get("delegations") or 0)
        saved = (sys.modules.get("tools.process_registry"), sys.modules.get("agent.subagents.background"))
        try:
            sys.modules["tools.process_registry"] = reg_stub
            sys.modules["agent.subagents.background"] = bg_stub
            r = R._readiness_work_counts()
            return "%d|%d|%d" % r
        finally:
            if saved[0] is None:
                sys.modules.pop("tools.process_registry", None)
            else:
                sys.modules["tools.process_registry"] = saved[0]
            if saved[1] is None:
                sys.modules.pop("agent.subagents.background", None)
            else:
                sys.modules["agent.subagents.background"] = saved[1]


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
