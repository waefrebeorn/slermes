"""twin for agent/lsp/cli.py:run_lsp_command."""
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
    PY_FN = "run_lsp_command"
    C_FN = "run_lsp_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        args = types.SimpleNamespace(lsp_command=fx.get("sub") or "bogus")
        return str(self._fn(args))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
