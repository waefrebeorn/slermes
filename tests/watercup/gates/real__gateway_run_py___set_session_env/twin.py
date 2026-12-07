"""twin for gateway/run.py:_set_session_env."""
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
    PY_FN = "_set_session_env"
    C_FN = "gw_set_session_env_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.session_context as _sc
        import gateway.session_detached as _sd
        import gateway.session_api_turn as _sat
        from gateway.config import Platform as _Platform
        cap = {}
        def _set_vars(**kw):
            cap.update(kw)
            return ["tok"]
        source = types.SimpleNamespace(platform=_Platform[(fx.get("platform") or "LOCAL").upper()], chat_id=fx.get("chat_id") or "", chat_type=fx.get("chat_type") or "", chat_name="", thread_id=fx.get("thread_id"), user_id=fx.get("user_id"), user_id_alt=None, user_name=None, scope_id=None, parent_chat_id=None, message_id=None, profile=None)
        context = types.SimpleNamespace(source=source, actor_user_id=None, actor_user_name=None, turn_event=None, session_key=fx.get("session_key") or "", session_id=fx.get("session_id") or "")
        saved = (_sc.set_session_vars, _sd.session_env_source, _sat.api_session_vars)
        R = object.__new__(mod.GatewayRunner)
        R.adapters = {}
        try:
            _sc.set_session_vars = _set_vars
            _sd.session_env_source = lambda runner, src: source
            _sat.api_session_vars = lambda: {"session_history_delivery": fx.get("history_delivery")}
            R._set_session_env(context)
            return "|".join([cap.get("platform") or "", cap.get("chat_id") or "", cap.get("chat_type") or "", cap.get("thread_id") or "", cap.get("user_id") or "", cap.get("session_key") or "", cap.get("session_id") or "", "1" if cap.get("async_delivery") else "0", str(cap.get("session_history_delivery"))])
        finally:
            (_sc.set_session_vars, _sd.session_env_source, _sat.api_session_vars) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
