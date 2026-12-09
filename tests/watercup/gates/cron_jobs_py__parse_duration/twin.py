"""twin for cron/jobs.py:parse_duration."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "parse_duration"
    C_FN = "cronjobs_parse_duration"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("cron.jobs")
        try:
            return str(mod.parse_duration(fx.get("s")))
        except ValueError as e:
            return "exc:ValueError:%s" % e

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
