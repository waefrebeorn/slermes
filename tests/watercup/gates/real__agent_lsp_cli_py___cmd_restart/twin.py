"""twin for agent/lsp/cli.py:_cmd_restart."""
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
    PY_FN = "_cmd_restart"
    C_FN = "_cmd_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
