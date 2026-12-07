"""twin for gateway/run.py:_build_document_context_note."""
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
    PY_FN = "_build_document_context_note"
    C_FN = "gw_build_document_context_note_ex"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return self._fn(fx.get("name") or "", fx.get("path") or "", fx.get("mtype") or "", content_inlined=bool(fx.get("inlined")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
