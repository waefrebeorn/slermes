from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_natural_every_to_cron"
    C_FN = "cronjobs_pure_natural_every_to_cron"

    def call(self, inp, inputs, idx=0):
        result = self._fn(inp)
        return result if result is not None else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
