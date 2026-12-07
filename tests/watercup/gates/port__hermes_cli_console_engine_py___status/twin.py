"""twin for hermes_cli/console_engine.py:_status."""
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
    PY_FN = "_status"
    C_FN = "_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        st_mod = None
        try:
            import hermes_cli.status as _st
            st_mod = _st
            saved = getattr(_st, "show_status", None)
            if saved is not None:
                _st.show_status = lambda args: print("ST")
        except Exception:
            pass
        try:
            r = self._fn(object(), fx.get("args") or [])
            return str(r)[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if st_mod is not None and saved is not None:
                st_mod.show_status = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
