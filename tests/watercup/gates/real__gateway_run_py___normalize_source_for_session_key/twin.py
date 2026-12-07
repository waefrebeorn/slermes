"""twin for gateway/run.py:_normalize_source_for_session_key."""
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
    PY_FN = "_normalize_source_for_session_key"
    C_FN = "gw_normalize_source_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import dataclasses as _dc
        @_dc.dataclass
        class _Src:
            thread_id: object = None
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        def _recover(source):
            if fx.get("raises"):
                raise RuntimeError("boom")
            return fx.get("recovered")
        R._recover_telegram_topic_thread_id = _recover
        source = _Src(thread_id=fx.get("orig_thread"))
        r = R._normalize_source_for_session_key(source)
        return "none" if r.thread_id is None else str(r.thread_id)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
