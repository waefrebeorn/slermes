"""twin for agent/background_review.py:_review_input_token_budget."""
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
    PY_MODULE = "agent/background_review.py"
    PY_FN = "_review_input_token_budget"
    C_FN = "_review_input_token_budget"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: the generated twin called _fn() with no args,
        # collapsing every input to the sandbox-config derived arm.
        # Pass the fixture task_cfg / context_length through instead.
        agent = None
        if "context_length" in fx:
            agent = types.SimpleNamespace(
                context_compressor=types.SimpleNamespace(
                    context_length=fx.get("context_length")))
        try:
            r = self._fn(fx.get("task_cfg"), agent)
            return "None" if r is None else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
