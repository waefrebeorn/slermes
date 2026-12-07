"""twin for gateway/platforms/base.py:_apply_topic_recovery."""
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
    PY_FN = "_apply_topic_recovery"
    C_FN = "gw_topic_recovery_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import dataclasses as _dc
        @_dc.dataclass
        class _Src:
            thread_id: object = None
        mod = self._mod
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
        def _recover(source):
            if fx.get("raises"):
                raise RuntimeError("boom")
            return fx.get("recovered")
        R._topic_recovery_fn = _recover if fx.get("has_fn") else None
        event = types.SimpleNamespace(source=_Src(thread_id=fx.get("orig_thread")))
        R._apply_topic_recovery(event)
        return "none" if event.source.thread_id is None else str(event.source.thread_id)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
