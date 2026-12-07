"""twin for agent/auxiliary_client.py:_current_aux_stream_deadline."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_current_aux_stream_deadline"
    C_FN = "auxc_current_aux_stream_deadline_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod._aux_stream_deadline, "value", None)
        saved_has = hasattr(mod._aux_stream_deadline, "value")
        try:
            if not fx.get("has"):
                try:
                    del mod._aux_stream_deadline.value
                except AttributeError:
                    pass
            elif fx.get("callable"):
                mod._aux_stream_deadline.value = lambda: fx.get("result")
            else:
                mod._aux_stream_deadline.value = fx.get("value")
            r = self._fn()
            return "none" if r is None else "%g" % r
        finally:
            if saved_has:
                mod._aux_stream_deadline.value = saved
            else:
                try:
                    del mod._aux_stream_deadline.value
                except AttributeError:
                    pass

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
