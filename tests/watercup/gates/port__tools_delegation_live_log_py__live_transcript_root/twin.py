'''twin for tools/delegation_live_log.py:live_transcript_root.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/live_log.py"
    PY_FN = "live_transcript_root"
    C_FN = "dll42_live_transcript_root_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        import hermes_constants as _hc
        import agent.subagents.live_log as _ll
        _orig = getattr(_hc, "get_hermes_dir", None)
        if _orig is not None:
            _hc.get_hermes_dir = lambda *a, **k: _P(fx.get("dir") or "")
        try:
            return str(_ll.live_transcript_root(_P(fx.get("home")) if fx.get("home") else None))
        finally:
            if _orig is not None: _hc.get_hermes_dir = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
