"""twin for hermes_cli/uninstall.py:run_gui_uninstall."""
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
    PY_FN = "run_gui_uninstall"
    C_FN = "run_gui_uninstall"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("hermes_cli.gui_uninstall")
            fake = types.ModuleType("hermes_cli.gui_uninstall")
            fake.gui_install_summary = lambda home: {"gui_installed": False}
            fake.desktop_install_record = lambda: Path("/nope/record")
            fake.agent_is_installed = lambda home: False
            fake.uninstall_gui = lambda home, **k: True
            orig_refuse = mod._refuse_if_steward_owned
            orig_home = mod.get_hermes_home
            try:
                sys.modules["hermes_cli.gui_uninstall"] = fake
                mod._refuse_if_steward_owned = lambda: None
                mod.get_hermes_home = lambda: Path(tempfile.mkdtemp(prefix="ve-guihome-"))
                args = types.SimpleNamespace(yes=True, dry_run=False)
                r = mod.run_gui_uninstall(args)
                return "%s" % (r is None)
            finally:
                mod._refuse_if_steward_owned = orig_refuse
                mod.get_hermes_home = orig_home
                if saved is None:
                    sys.modules.pop("hermes_cli.gui_uninstall", None)
                else:
                    sys.modules["hermes_cli.gui_uninstall"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
