"""twin for agent/lsp/cli.py:register_subparser."""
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
    PY_FN = "register_subparser"
    C_FN = "register_subparser"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        parser = argparse.ArgumentParser()
        subs = parser.add_subparsers(dest="command")
        self._fn(subs)
        args = parser.parse_args(["lsp", "status"])
        return "%s:%s" % (getattr(args.func, "__name__", ""), getattr(args, "lsp_command", ""))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
