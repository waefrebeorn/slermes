"""twin for gateway/run.py:_is_telegram_dm_topic_target."""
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
    PY_FN = "_is_telegram_dm_topic_target"
    C_FN = "gw_dm_topic_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from gateway.config import Platform as _Platform
        plat = _Platform.TELEGRAM if fx.get("is_telegram") else _Platform.DISCORD
        kind = fx.get("adapter_kind") or 0
        class _Adapter:
            def _get_dm_topic_info(self, chat_id, thread_id):
                if kind == 3:
                    raise RuntimeError("boom")
                if kind == 1:
                    return {"topic": 1}
                return "not-a-dict"
        adapter = _Adapter() if kind else None
        thread = None if fx.get("thread_none") else "7"
        r = mod.GatewayRunner._is_telegram_dm_topic_target(plat, "123", thread, chat_type=("dm" if fx.get("chat_dm") else None), adapter=adapter)
        return "1" if r else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
