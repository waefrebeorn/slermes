"""twin for gateway/run.py:_strip_response_attachments_for_direct_send."""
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
    PY_FN = "_strip_response_attachments_for_direct_send"
    C_FN = "gw_strip_attachments_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _Adapter:
            def extract_media(self, text):
                return ([], text)
        return self._fn(fx.get("response") or "", _Adapter())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
