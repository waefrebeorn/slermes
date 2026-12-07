"""twin for gateway/platforms/api_server.py:_handle_delete_session."""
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
    PY_FN = "_handle_delete_session"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        import gateway.platforms.api_server_store as _store_mod
        import hermes_constants as _hc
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
        R.gateway_runner = None
        R._session_db_unavailable = lambda: "UNAVAIL"
        async def _get(sid):
            return (None, "ERRRESP") if fx.get("get_err") else ({"id": sid}, None)
        R._get_existing_session_or_404 = _get
        async def _ensure():
            return object()
        R._ensure_store_async = _ensure
        R._store_beside = lambda db: (None if fx.get("store_none") else object())
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        import gateway.session_ingress_media as _sim
        _saved_sim = getattr(_sim, "collect_unheld_api_images", None)
        saved = (mod.web, _store_mod.delete_session, _hc.get_hermes_home)
        try:
            mod.web = _web_stub
            _store_mod.delete_session = lambda store, sid, sdir: bool(fx.get("deleted"))
            if _saved_sim is not None:
                _sim.collect_unheld_api_images = lambda *a, **kw: []
            _hc.get_hermes_home = lambda: fx.get("home") or "/tmp/h"
            req = types.SimpleNamespace(match_info={"session_id": fx.get("session_id") or "s1"}, app={}, headers={})
            r = _aio.run(R._handle_delete_session(req))
            if r == "ERRRESP":
                return "ERR"
            if r == "UNAVAIL":
                return "UNAVAIL"
            p = seen.get("payload") or {}
            return "deleted" if p.get("deleted") else "notfound"
        finally:
            (mod.web, _store_mod.delete_session, _hc.get_hermes_home) = saved
            if _saved_sim is not None:
                _sim.collect_unheld_api_images = _saved_sim

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
