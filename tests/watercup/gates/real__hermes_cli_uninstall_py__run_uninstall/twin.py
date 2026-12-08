"""twin for hermes_cli/uninstall.py:run_uninstall."""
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
    PY_FN = "run_uninstall"
    C_FN = "run_uninstall"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctx
            mod = self._mod
            saved = sys.modules.get("hermes_cli.data_cleanup")
            fake = types.ModuleType("hermes_cli.data_cleanup")
            fake.guard_data_removal_home = lambda home, root: home
            fake.guard_whole_home_removal = lambda home, root: home
            orig_refuse = mod._refuse_if_steward_owned
            orig_home = mod.get_hermes_home
            orig_root = mod.get_project_root
            d = Path(tempfile.mkdtemp(prefix="ve-runun-"))
            home = d / "home"
            home.mkdir(parents=True)
            proot = d / "root"
            proot.mkdir(parents=True)
            try:
                sys.modules["hermes_cli.data_cleanup"] = fake
                mod._refuse_if_steward_owned = lambda: None
                mod.get_hermes_home = lambda: home
                mod.get_project_root = lambda: proot
                buf = io.StringIO()
                args = types.SimpleNamespace(dry_run=True, full=False, yes=False)
                with _ctx.redirect_stdout(buf):
                    mod.run_uninstall(args)
                out = buf.getvalue()
                return "%s:%s" % ("Dry run: no files" in out, str(proot) in out)
            finally:
                mod._refuse_if_steward_owned = orig_refuse
                mod.get_hermes_home = orig_home
                mod.get_project_root = orig_root
                if saved is None:
                    sys.modules.pop("hermes_cli.data_cleanup", None)
                else:
                    sys.modules["hermes_cli.data_cleanup"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
