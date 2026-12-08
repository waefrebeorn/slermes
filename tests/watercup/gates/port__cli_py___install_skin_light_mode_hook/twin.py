"""twin for hermes_cli/cli_render.py:_install_skin_light_mode_hook."""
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
    PY_FN = "_install_skin_light_mode_hook"
    C_FN = "_install_skin_light_mode_hook"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import importlib as _il
            mod = self._mod
            sk = _il.import_module("hermes_cli.skin_engine")
            SC = sk.SkinConfig
            before = bool(getattr(SC, "_hermes_light_mode_hook_installed", False))
            mod._install_skin_light_mode_hook()
            after = bool(getattr(SC, "_hermes_light_mode_hook_installed", False))
            return "%s:%s:%s" % (before, after, SC.get_color.__name__)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
