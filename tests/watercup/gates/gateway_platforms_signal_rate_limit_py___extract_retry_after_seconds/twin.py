"""twin for plugins/platforms/signal/signal_rate_limit.py:_extract_retry_after_seconds."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/signal/signal_rate_limit.py"
    PY_FN = "_extract_retry_after_seconds"
    C_FN = "cli_gateway_platforms_signal_rate_limit__extract_retry_after_seconds"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("plugins.platforms.signal.signal_rate_limit")
        r = mod._extract_retry_after_seconds(fx.get("err"))
        return "null" if r is None else str(int(r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
