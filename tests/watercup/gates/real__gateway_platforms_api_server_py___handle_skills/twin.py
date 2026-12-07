"""twin for gateway/platforms/api_server.py:_handle_skills."""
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
    PY_FN = "_handle_skills"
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
        R._api_key = "K"
        R._check_auth = lambda req: None
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        skills_stub = types.ModuleType("tools.skills_tool")
        def _find(skip_disabled=False):
            if fx.get("raises"):
                raise RuntimeError("skills boom")
            return list(fx.get("skills") or [])
        skills_stub.find_all_skills = _find
        skills_stub.sort_skills = lambda lst: lst
        saved = (mod.web, sys.modules.get("tools.skills_tool"))
        saved_err = mod._error_response
        try:
            mod.web = _web_stub
            sys.modules["tools.skills_tool"] = skills_stub
            mod._error_response = lambda msg, status, **kw: "ERR%d" % status
            r = _aio.run(R._handle_skills(types.SimpleNamespace(headers={})))
            if isinstance(r, str) and r.startswith("ERR"):
                return r
            data = seen["payload"]["data"] if "data" in seen.get("payload", {}) else seen["payload"]
            if isinstance(data, dict):
                data = data.get("skills") or data.get("data") or []
            parts = []
            for s in data:
                if isinstance(s, dict):
                    parts.append("%s:%s:%s" % (s.get("name"), s.get("description"), s.get("category")))
                else:
                    parts.append(str(s))
            return ";".join(parts)
        finally:
            mod.web = saved[0]
            mod._error_response = saved_err
            if saved[1] is None:
                sys.modules.pop("tools.skills_tool", None)
            else:
                sys.modules["tools.skills_tool"] = saved[1]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
