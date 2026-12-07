"""twin for agent/auxiliary_client.py:_relay_sync_stream."""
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
    PY_FN = "_relay_sync_stream"
    C_FN = "_relay_sync_stream"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        wire = types.ModuleType("agent.auxiliary_wire")
        wire.prepare_chat_messages = lambda client, kwargs: kwargs
        wire.relay_chat_metadata = lambda *a, **kw: {}
        saved_wire = sys.modules.get("agent.auxiliary_wire")
        mod = self._mod
        saved_meta = getattr(mod, "_relay_auxiliary_metadata", None)
        saved_bypass = getattr(mod, "bypass_chat_sdk_request_transform", None)
        class _Completions:
            def create(self, **kw):
                return "stream-sentinel"
        client = types.SimpleNamespace(chat=types.SimpleNamespace(completions=_Completions()))
        try:
            sys.modules["agent.auxiliary_wire"] = wire
            if saved_meta is not None:
                mod._relay_auxiliary_metadata = lambda provider=None, api_mode=None: None
            if saved_bypass is not None:
                mod.bypass_chat_sdk_request_transform = lambda req, client=None: req
            r = self._fn(client, {"model": "m"})
            return str(r)
        finally:
            if saved_wire is None:
                sys.modules.pop("agent.auxiliary_wire", None)
            else:
                sys.modules["agent.auxiliary_wire"] = saved_wire
            if saved_meta is not None:
                mod._relay_auxiliary_metadata = saved_meta
            if saved_bypass is not None:
                mod.bypass_chat_sdk_request_transform = saved_bypass

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
