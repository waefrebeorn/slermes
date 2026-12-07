"""twin for hermes_cli/console_engine.py:_summaries_from_parser."""
import argparse
import contextlib
import io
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
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_summaries_from_parser"
    C_FN = "_summaries_from_parser"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        parser = argparse.ArgumentParser(prog="x")
        subs = parser.add_subparsers()
        subs.add_parser("sub", help="Sub help")
        try:
            r = self._fn(parser)
            return sorted(r.values())[0] if isinstance(r, dict) and r else "empty"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
