"""twin for gateway/platforms/api_server.py:_session_model_override_for."""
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
    PY_FN = "_session_model_override_for"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.run as _grun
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
        saved = _grun._gateway_runner_ref
        try:
            if fx.get("runner_present"):
                ov = {"model": fx.get("override_pack")} if fx.get("override_pack") else None
                runner = types.SimpleNamespace(_session_model_overrides={fx.get("session_key"): ov} if ov else {})
                _grun._gateway_runner_ref = lambda: runner
            else:
                _grun._gateway_runner_ref = lambda: None
            r = R._session_model_override_for(fx.get("session_key"))
            return (r.get("model") or "none") if isinstance(r, dict) else "none"
        finally:
            _grun._gateway_runner_ref = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
