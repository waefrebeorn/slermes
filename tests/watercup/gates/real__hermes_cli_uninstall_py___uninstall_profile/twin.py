"""twin for hermes_cli/uninstall.py:_uninstall_profile."""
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
    PY_MODULE = "hermes_cli/uninstall.py"
    PY_FN = "_uninstall_profile"
    C_FN = "_uninstall_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import subprocess as _sp
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-unprof-"))
            prof_dir = d / "profiles" / "work"
            prof_dir.mkdir(parents=True)
            (prof_dir / "f.txt").write_text("x", encoding="utf-8")
            alias = d / "alias-link"
            alias.write_text("wrapper", encoding="utf-8")
            prof = types.SimpleNamespace(name="work", path=prof_dir, alias_path=alias)
            orig_run = _sp.run
            calls = []
            def _fake_run(args, **kw):
                calls.append(list(args))
                return types.SimpleNamespace(returncode=0)
            try:
                _sp.run = _fake_run
                mod._uninstall_profile(prof)
                return "%d:%s:%s:%s" % (len(calls), "stop" in calls[0], "uninstall" in calls[1] if len(calls) > 1 else False, prof_dir.exists())
            finally:
                _sp.run = orig_run
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
