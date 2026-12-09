"""twin for agent/background_review.py:_snapshot_review_usage."""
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
    PY_FN = "_snapshot_review_usage"
    C_FN = "_snapshot_review_usage"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: the generated twin passed a fixed
        # SimpleNamespace(model="m") and rendered only the key
        # count. Materialize the agent from the fixture and
        # render the snapshot values instead.
        adict = fx.get("agent") if isinstance(fx.get("agent"), dict) else {}
        agent = types.SimpleNamespace(**adict)
        try:
            r = self._fn(agent)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        return ("model=%s|provider=%s|base_url=%s|in=%s|out=%s|cr=%s|cw=%s|rt=%s|api=%s|est=%s" % (
            r.get("model"), r.get("provider"), r.get("base_url"),
            r.get("input_tokens"), r.get("output_tokens"), r.get("cache_read_tokens"),
            r.get("cache_write_tokens"), r.get("reasoning_tokens"), r.get("api_calls"),
            r.get("estimated_cost_usd")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
