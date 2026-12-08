"""twin for hermes_cli/cli_render.py:_build_compact_banner."""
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
    PY_MODULE = "hermes_cli/cli_render.py"
    PY_FN = "_build_compact_banner"
    C_FN = "_build_compact_banner"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import shutil
            import importlib as _il
            mod = self._mod
            skmod = _il.import_module("hermes_cli.skin_engine")
            orig_skin = skmod.get_active_skin
            orig_size = shutil.get_terminal_size
            orig_fast = os.environ.pop("HERMES_FAST_STARTUP_BANNER", None)
            class _Skin:
                name = "default"
                def get_color(self, key, default=""):
                    return default
            try:
                skmod.get_active_skin = lambda: _Skin()
                shutil.get_terminal_size = lambda fallback=(80, 24): types.SimpleNamespace(columns=100, lines=40)
                out = mod._build_compact_banner()
                return "%d:%s:%s" % (len(out), "NOUS HERMES" in out, out.startswith("\n[bold"))
            finally:
                skmod.get_active_skin = orig_skin
                shutil.get_terminal_size = orig_size
                if orig_fast is not None:
                    os.environ["HERMES_FAST_STARTUP_BANNER"] = orig_fast
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
