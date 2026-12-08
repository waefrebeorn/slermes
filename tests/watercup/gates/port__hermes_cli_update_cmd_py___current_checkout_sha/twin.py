"""twin for hermes_cli/update_cmd_fleet.py:_current_checkout_sha."""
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
    PY_MODULE = "hermes_cli/update_cmd_fleet.py"
    PY_FN = "_current_checkout_sha"
    C_FN = "_current_checkout_sha"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved_v = sys.modules.get("hermes_cli.version_info")
            saved_c = sys.modules.get("hermes_cli.update_cmd")
            vi = types.ModuleType("hermes_cli.version_info")
            vi.read_checkout_sha = lambda: "sha-from-version"
            cmd = types.ModuleType("hermes_cli.update_cmd")
            cmd._capture_head_sha = lambda cmd_, root: "sha-from-git"
            cmd._m = lambda: types.SimpleNamespace(PROJECT_ROOT=Path("x"))
            try:
                sys.modules["hermes_cli.version_info"] = vi
                sys.modules["hermes_cli.update_cmd"] = cmd
                a = mod._current_checkout_sha()
                def _boom():
                    raise RuntimeError("no version")
                vi.read_checkout_sha = _boom
                b = mod._current_checkout_sha()
                return "%s|%s" % (a, b)
            finally:
                for _k, _v in (("hermes_cli.version_info", saved_v), ("hermes_cli.update_cmd", saved_c)):
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
