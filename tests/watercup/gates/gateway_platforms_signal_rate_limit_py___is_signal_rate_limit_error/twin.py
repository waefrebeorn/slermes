"""twin for plugins/platforms/signal/signal_rate_limit.py:_is_signal_rate_limit_error."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/signal/signal_rate_limit.py"
    PY_FN = "_is_signal_rate_limit_error"
    C_FN = "cli_gateway_platforms_signal_rate_limit__is_signal_rate_limit_error"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("plugins.platforms.signal.signal_rate_limit")
        return "true" if mod._is_signal_rate_limit_error(fx.get("err")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
