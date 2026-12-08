"""twin for agent/lsp/cli.py:_cmd_install_all."""
import argparse
import io
import contextlib
import importlib
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/cli.py"
    PY_FN = "_cmd_install_all"
    C_FN = "_cmd_install_all"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        home = Path(tempfile.mkdtemp(prefix="ve-clihome-"))
        hc = importlib.import_module("hermes_constants")
        hc.get_hermes_home = lambda: home
        inst = importlib.import_module("agent.lsp.install")
        inst.try_install = lambda pkg, strategy="auto": None
        return str(self._fn(False))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
