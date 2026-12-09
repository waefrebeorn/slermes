"""twin for agent/curator_backup.py:_read_manifest."""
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
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/curator_backup.py"
    PY_FN = "_read_manifest"
    C_FN = "_read_manifest"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-manifest-"))
            # Strengthened: the generated twin wrote one fixed
            # manifest for every input. Write the fixture text
            # (manifest_text verbatim, else manifest as JSON).
            if "manifest_text_hex" in fx:
                (d / "manifest.json").write_bytes(bytes.fromhex(str(fx.get("manifest_text_hex"))))
            elif "manifest_text" in fx:
                (d / "manifest.json").write_text(str(fx.get("manifest_text")), encoding="utf-8")
            elif "manifest" in fx:
                (d / "manifest.json").write_text(json.dumps(fx.get("manifest")), encoding="utf-8")
            r = mod._read_manifest(d)
            if isinstance(r, dict):
                return "id=%s|reason=%s|keys=%s" % (
                    r.get("id"), r.get("reason"),
                    ",".join(sorted(str(k) for k in r.keys())))
            return "type:%s" % type(r).__name__
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
