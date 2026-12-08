"""twin for hermes_cli/cli_render.py:_record_output_history_entry."""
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
    PY_FN = "_record_output_history_entry"
    C_FN = "_record_output_history_entry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import cli as _climod
            mod = self._mod
            orig_hist = _climod._OUTPUT_HISTORY
            orig_en = _climod._OUTPUT_HISTORY_ENABLED
            orig_rep = _climod._OUTPUT_HISTORY_REPLAYING
            orig_sup = _climod._OUTPUT_HISTORY_SUPPRESSED
            try:
                _climod._OUTPUT_HISTORY = []
                _climod._OUTPUT_HISTORY_ENABLED = True
                _climod._OUTPUT_HISTORY_REPLAYING = False
                _climod._OUTPUT_HISTORY_SUPPRESSED = False
                mod._record_output_history_entry("entry-1")
                n = len(_climod._OUTPUT_HISTORY)
                first = _climod._OUTPUT_HISTORY[0] if n else "-"
                return "%d:%s" % (n, first)
            finally:
                _climod._OUTPUT_HISTORY = orig_hist
                _climod._OUTPUT_HISTORY_ENABLED = orig_en
                _climod._OUTPUT_HISTORY_REPLAYING = orig_rep
                _climod._OUTPUT_HISTORY_SUPPRESSED = orig_sup
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
