"""twin for hermes_cli/web_server_cron.py:_validate_dashboard_cron_effective_job.

LIVE raises HTTPException(400, detail=...). The exception is caught INSIDE call() and returned as a tagged
tuple, because raising through the runtime's tracer loses the detail text -- which is exactly what the
dashboard shows the user, so it has to be in the cup.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_cron.py"
    PY_FN = "_validate_dashboard_cron_effective_job"
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        job = json.loads(inp)
        try:
            self._fn(job)
            return ("ok",)
        except Exception as e:
            return ("err", getattr(e, "status_code", ""), getattr(e, "detail", str(e)))

    def norm(self, c, result):
        if isinstance(result, tuple) and result and result[0] == "err":
            c.valstr("ok=0;status=%s;d=%s" % (result[1], result[2]))
        else:
            c.valstr("ok=1;status=0;d=")


_t = _Twin()
trace = _t.trace
run = _t.run
