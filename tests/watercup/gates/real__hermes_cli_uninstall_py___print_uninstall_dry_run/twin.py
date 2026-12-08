"""twin for hermes_cli/uninstall.py:_print_uninstall_dry_run."""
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
    PY_FN = "_print_uninstall_dry_run"
    C_FN = "_print_uninstall_dry_run"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctx
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-dryrun-"))
            proot = d / "root"
            home = d / "home"
            buf = io.StringIO()
            with _ctx.redirect_stdout(buf):
                mod._print_uninstall_dry_run(project_root=proot, hermes_home=home, full_uninstall=False)
            out = buf.getvalue()
            return "%s:%s:%s" % ("Dry run: no files" in out, "Keep Hermes config/data:" in out, str(proot) in out)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
