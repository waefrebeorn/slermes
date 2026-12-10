'''twin for hermes_cli/web_server.py:_parse_expiry_ts.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_parse_expiry_ts"
    C_FN = "ws39_parse_expiry_ts_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_routers.messaging as _msg
        import time as _time
        _orig = getattr(_time, "time", None)
        if _orig is not None:
            _time.time = lambda: fx.get("now") or 0.0
        try:
            return repr(_msg._parse_expiry_ts(fx.get("value") or ""))
        finally:
            if _orig is not None:
                _time.time = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
