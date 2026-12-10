'''twin for hermes_cli/nous_billing.py:_retry_after_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/nous_billing.py"
    PY_FN = "_retry_after_seconds"
    C_FN = "nb34_retry_after_seconds_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import agent.retry_utils as _ru
        mod = _sys.modules.get("hermes_cli.nous_billing")
        _orig = getattr(_ru, "parse_retry_after_seconds", None)
        if _orig is not None:
            _ru.parse_retry_after_seconds = lambda h: fx.get("seconds")
        try:
            r = mod._retry_after_seconds({})
            return "null" if r is None else str(r)
        finally:
            if _orig is not None:
                _ru.parse_retry_after_seconds = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
