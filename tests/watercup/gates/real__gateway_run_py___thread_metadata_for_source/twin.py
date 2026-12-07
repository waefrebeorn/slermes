"""twin for gateway/run.py:_thread_metadata_for_source."""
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
    PY_FN = "_thread_metadata_for_source"
    C_FN = "*gw_thread_metadata_source_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.session_context as _sc
        from gateway.config import Platform as _Platform
        R = object.__new__(mod.GatewayRunner)
        R._thread_metadata_for_target = lambda *a, **kw: fx.get("target_meta")
        saved = _sc.source_route_metadata
        source = types.SimpleNamespace(platform=(_Platform.SLACK if fx.get("is_slack") else _Platform.TELEGRAM), chat_id="c1", thread_id="t1", chat_type="dm", message_id=fx.get("reply_to"), scope_id=fx.get("scope_id"), user_id=fx.get("user_id"), profile=fx.get("profile"))
        try:
            _sc.source_route_metadata = lambda src, meta: meta
            r = R._thread_metadata_for_source(source, reply_to_message_id=fx.get("reply_to"))
            return "none" if r is None else json.dumps(r)
        finally:
            _sc.source_route_metadata = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
