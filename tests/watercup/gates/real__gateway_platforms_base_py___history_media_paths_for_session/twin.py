"""twin for gateway/platforms/base.py:_history_media_paths_for_session."""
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
    PY_FN = "_history_media_paths_for_session"
    C_FN = "*gw_history_trim_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.run_media_append as _rma
        class _Store:
            def peek_session_id(self, key):
                return fx.get("session_id")
            def load_transcript(self, sid):
                if fx.get("raise_read"):
                    raise _rma.TranscriptReadError("boom")
                return fx.get("transcript")
        saved_collect = _rma._collect_history_media_paths
        R = object.__new__(mod.BasePlatformAdapter) if False else None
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
        R._session_store = _Store() if fx.get("has_store") else None
        try:
            _rma._collect_history_media_paths = lambda hist: hist
            r = R._history_media_paths_for_session(fx.get("key") or "k1")
            return "none" if r is None else json.dumps(r)
        finally:
            _rma._collect_history_media_paths = saved_collect

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
