"""twin for gateway/platforms/base.py:build_auto_tts_output_path."""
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
    PY_FN = "build_auto_tts_output_path"
    C_FN = "gw_tts_path_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import uuid as _uuid
        import tempfile as _tf
        saved = (_tf.gettempdir, _uuid.uuid4)
        try:
            _tf.gettempdir = lambda: "TEMPDIR"
            _uuid.uuid4 = lambda: _uuid.UUID(int=0x0123456789ab0123456789ab01234567)
            from gateway.config import Platform as _Platform
            plat = _Platform[(fx.get("platform") or "LOCAL").upper()]
            r = self._fn(plat)
            return r.replace("\\", "/")
        finally:
            _tf.gettempdir, _uuid.uuid4 = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
