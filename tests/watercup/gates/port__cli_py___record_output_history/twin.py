"""twin for hermes_cli/cli_render.py:_record_output_history."""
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
    PY_FN = "_record_output_history"
    C_FN = "_record_output_history"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            cli_mod = mod._cli()
            orig = list(cli_mod._OUTPUT_HISTORY)
            try:
                cli_mod._OUTPUT_HISTORY.clear()
                mod._record_output_history("a\nb\n", force=True)
                hist = cli_mod._OUTPUT_HISTORY
                return "%d:%s:%s" % (len(hist), hist[-1], hist[-1].width is None)
            finally:
                cli_mod._OUTPUT_HISTORY.clear()
            cli_mod._OUTPUT_HISTORY.extend(orig)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
