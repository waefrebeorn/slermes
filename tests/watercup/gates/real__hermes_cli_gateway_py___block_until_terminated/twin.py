"""twin for hermes_cli/gateway.py:_block_until_terminated."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_block_until_terminated"
    C_FN = "_block_until_terminated"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import signal as _sig
        saved_signal = _sig.signal
        saved_pause = getattr(_sig, "pause", None)
        handlers = {}
        class _Break(Exception):
            pass
        try:
            _sig.signal = lambda signum, handler: handlers.update({signum: handler})
            def _pause():
                handlers[_sig.SIGTERM](_sig.SIGTERM, None)
            _sig.pause = _pause
            try:
                self._fn()
                return "returned"
            except SystemExit as e:
                return str(e.code)
        finally:
            _sig.signal = saved_signal
            if saved_pause is None:
                try:
                    del _sig.pause
                except AttributeError:
                    pass
            else:
                _sig.pause = saved_pause

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
