"""twin for tools/environments/vercel_sandbox.py:_vercel_bulk_download."""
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
    PY_MODULE = "tools/environments/vercel_sandbox.py"
    PY_FN = "_vercel_bulk_download"
    C_FN = "_vercel_bulk_download"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Env = vars(mod).get("VercelSandboxEnvironment")
            obj = object.__new__(Env)
            obj._workspace_root = "/vercel/sandbox"
            obj._remote_home = "/home/sandbox"
            class _Res:
                def output(self):
                    return ""
                exit_code = 0
            class _SB:
                def __init__(self):
                    self.scripts = []
                    self.dls = []
                def run_command(self, *a, **k):
                    self.scripts.append(a)
                    return _Res()
                def download_file(self, remote, dest):
                    self.dls.append((remote, str(dest)))
                    Path(dest).write_bytes(b"tarbytes")
            obj._sandbox = _SB()
            d = Path(tempfile.mkdtemp(prefix="ve-down-"))
            dest = d / "out.tar"
            obj._vercel_bulk_download(dest)
            sb = obj._sandbox
            return "%s:%d:%s:%s" % (dest.read_bytes() == b"tarbytes", len(sb.dls), "tar cf" in str(sb.scripts[0]), "rm -f" in str(sb.scripts[-1]))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
