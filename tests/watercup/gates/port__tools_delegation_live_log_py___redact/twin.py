'''twin for tools/delegation_live_log.py:_redact.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/live_log.py"
    PY_FN = "_redact"
    C_FN = "dll42_redact_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import agent.redact as _redact
        import agent.subagents.live_log as _ll
        _orig = getattr(_redact, "redact_sensitive_text", None)
        if fx.get("raises"):
            def _boom(text, force = True):
                raise RuntimeError("redact boom")
            if _orig is not None: _redact.redact_sensitive_text = _boom
        else:
            if _orig is not None: _redact.redact_sensitive_text = lambda text, force = True: fx.get("redacted")
        try:
            return _ll._redact(fx.get("text") or "")
        finally:
            if _orig is not None: _redact.redact_sensitive_text = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
