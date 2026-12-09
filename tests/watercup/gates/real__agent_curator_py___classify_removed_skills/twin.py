"""twin for agent/curator.py:_classify_removed_skills."""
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
    PY_MODULE = "agent/curator.py"
    PY_FN = "_classify_removed_skills"
    C_FN = "_classify_removed_skills"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin classified empty
            # lists for every input. Pass fixture values and
            # render entries, not just counts.
            r = self._fn(fx.get("removed") or [], fx.get("added") or [],
                         set(fx.get("after_names") or []), fx.get("tool_calls") or [])
            cons = ";".join("%s>%s@%s" % (e.get("name"), e.get("into"), e.get("evidence"))
                            for e in (r.get("consolidated") or []))
            pruned = ",".join(str(e.get("name")) for e in (r.get("pruned") or []))
            return "cons:%s|pruned:%s" % (cons, pruned)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
