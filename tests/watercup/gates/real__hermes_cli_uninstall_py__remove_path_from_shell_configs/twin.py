"""twin for hermes_cli/uninstall.py:remove_path_from_shell_configs."""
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
    PY_FN = "remove_path_from_shell_configs"
    C_FN = "remove_path_from_shell_configs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-rc-"))
            rc = d / ".bashrc"
            rc.write_text("# Hermes Agent\nexport PATH=\"$HOME/.hermes/bin:$PATH\"\nexport EDITOR=vim\nexport PATH=$HOME/.hermes/git/cmd:$PATH\nkeep this\n", encoding="utf-8")
            orig = mod.find_shell_configs
            try:
                mod.find_shell_configs = lambda: [rc]
                removed = mod.remove_path_from_shell_configs()
                new = rc.read_text(encoding="utf-8")
                return "%d:%s:%s:%s" % (len(removed), "EDITOR=vim" in new, ".hermes/bin" not in new, "keep this" in new)
            finally:
                mod.find_shell_configs = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
