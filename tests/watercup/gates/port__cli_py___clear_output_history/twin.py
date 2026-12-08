"""twin for hermes_cli/cli_render.py:_clear_output_history."""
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
    PY_FN = "_clear_output_history"
    C_FN = "_clear_output_history"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            cli_mod = mod._cli()
            cli_mod._OUTPUT_HISTORY.clear()
            cli_mod._OUTPUT_HISTORY.extend(["x", "y"])
            mod._clear_output_history()
            return "%d:%s" % (len(cli_mod._OUTPUT_HISTORY), mod._chrome_floor())
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
