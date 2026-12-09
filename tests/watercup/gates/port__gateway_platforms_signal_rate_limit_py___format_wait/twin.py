"""twin for plugins/platforms/signal/signal_rate_limit.py:_format_wait."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/signal/signal_rate_limit.py"
    PY_FN = "_format_wait"
    C_FN = "cli_gateway_platforms_signal_rate_limit__format_wait"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("plugins.platforms.signal.signal_rate_limit")
        return mod._format_wait(fx.get("seconds") or 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
