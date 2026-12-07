"""twin for gateway/platforms/api_server.py:_handle_model_options."""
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
    PY_FN = "_handle_model_options"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        import hermes_cli.inventory as _inv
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
        R._check_auth = lambda req: None
        R._api_key = "K"
        seen = {}
        def _build(ctx, include_unconfigured=True, refresh=False):
            seen.update(include_unconfigured=include_unconfigured, refresh=refresh)
            return {"tag": fx.get("payload_tag")}
        saved = (_inv.build_model_options_payload, _inv.load_picker_context, mod.web)
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        try:
            _inv.build_model_options_payload = _build
            _inv.load_picker_context = lambda: {}
            mod.web = types.SimpleNamespace(json_response=_jr)
            req = types.SimpleNamespace(query=dict(fx.get("query") or {}), headers={})
            _aio.run(R._handle_model_options(req))
            return "%s|%s|%s" % (seen["payload"]["tag"], seen.get("refresh"), seen.get("include_unconfigured"))
        finally:
            (_inv.build_model_options_payload, _inv.load_picker_context, mod.web) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
