"""twin for tools/cronjob_tools.py:_gateway_liveness_notice (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "cron/job_args.py"
    PY_FN = "_gateway_liveness_notice"
    C_FN = "_gateway_liveness_notice"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
