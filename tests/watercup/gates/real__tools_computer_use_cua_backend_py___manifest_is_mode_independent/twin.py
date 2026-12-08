"""twin for tools/computer_use/cua_backend.py:_manifest_is_mode_independent."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use/cua_backend.py"
    PY_FN = "_manifest_is_mode_independent"
    C_FN = "_manifest_is_mode_independent"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-manifest-"))
            p3 = d / "v3.yaml"
            p3.write_text("version: 3\n", encoding="utf-8")
            p2 = d / "v2.yaml"
            p2.write_text("version: 2\n", encoding="utf-8")
            pb = d / "bad.yaml"
            pb.write_text("::: [unclosed\n", encoding="utf-8")
            pt = d / "bool.yaml"
            pt.write_text("version: true\n", encoding="utf-8")
            return "%s:%s:%s:%s" % (mod._manifest_is_mode_independent(str(p3)), mod._manifest_is_mode_independent(str(p2)), mod._manifest_is_mode_independent(str(pb)), mod._manifest_is_mode_independent(str(pt)))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
