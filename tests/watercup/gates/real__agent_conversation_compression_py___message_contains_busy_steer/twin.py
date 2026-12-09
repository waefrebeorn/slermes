"""twin for agent/conversation_compression.py:_message_contains_busy_steer."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_message_contains_busy_steer"
    C_FN = "_message_contains_busy_steer"

    def call(self, inp, inputs, idx=0):
        # Seam-align _steer_markers with the C port's markers_from_in:
        # the fixture's "markers" [open, close] scripts the seam on the
        # Python side (patching the live fn's module global for this
        # call only, restored after), mirroring in.markers on the C
        # side. No markers key -> fallback literals, same defaults.
        fx = json.loads(inp)
        g = self._fn.__globals__
        orig = g.get("_steer_markers")
        markers = fx.get("markers")
        if markers:
            g["_steer_markers"] = lambda: (markers[0], markers[1])
        try:
            return str(self._fn(fx.get("message")))
        finally:
            if markers and orig is not None:
                g["_steer_markers"] = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
