"""twin for agent/context_compressor.py:_find_context_summaries."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_find_context_summaries"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        flags = list(fx.get("summary_flags") or [])
        _Sub._is_context_summary_message = classmethod(lambda cls, m: bool(flags[m.get("i")]) if isinstance(m, dict) and m.get("i") is not None else False)
        _Sub._strip_summary_prefix = classmethod(lambda cls, text: text)
        saved = mod.strip_archive_list
        try:
            mod.strip_archive_list = lambda text: text
            msgs = []
            for i, m in enumerate(fx.get("messages") or []):
                mm = dict(m)
                mm["i"] = i
                msgs.append(mm)
            r = _Sub._find_context_summaries(msgs, int(fx.get("start") or 0), int(fx.get("end") or 0))
            return ";".join("%d:%s" % (i, t) for i, t in r) if r else "none"
        finally:
            mod.strip_archive_list = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
