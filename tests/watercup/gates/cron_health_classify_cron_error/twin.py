"""twin for agent/monitoring/cron_health.py:classify_cron_error."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/monitoring/cron_health.py"
    PY_FN = "classify_cron_error"
    C_FN = "classify_cron_error"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.monitoring.cron_health")
        return mod.classify_cron_error(fx.get("raw"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
