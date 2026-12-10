'''twin for tools/browser_supervisor.py:_redact_cdp_error_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/browser_supervisor.py"
    PY_FN = "_redact_cdp_error_text"
    C_FN = "bsr41_redact_cdp_error_text_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import agent.redact as _redact
        mod = _sys.modules.get("tools.browser_supervisor")
        _orig = getattr(_redact, "redact_cdp_url", None)
        if _orig is not None:
            if fx.get("raises"):
                def _boom(s):
                    raise RuntimeError("redact boom")
                _redact.redact_cdp_url = _boom
            else:
                _redact.redact_cdp_url = lambda s: fx.get("redacted")
        try:
            return mod._redact_cdp_error_text(fx.get("exc") or "")
        finally:
            if _orig is not None:
                _redact.redact_cdp_url = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
