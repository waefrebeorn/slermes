"""twin for gateway/platforms/base.py:filter_media_delivery_paths."""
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
    PY_FN = "filter_media_delivery_paths"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._validated_delivery_path
        acc = fx.get("accepted") or []
        def _validate(raw, session_key="", label="", dropped=None):
            return raw if raw in acc else None
        try:
            mod._validated_delivery_path = _validate
            r = mod.BasePlatformAdapter.filter_media_delivery_paths([(e.get("path"), bool(e.get("voice"))) for e in (fx.get("input") or [])], fx.get("session_key") or "")
            return ";".join("%s|%d" % (p, 1 if v else 0) for p, v in r)
        finally:
            mod._validated_delivery_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
