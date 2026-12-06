from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_parse_clock_time"
    C_FN = "cronjobs_pure_parse_clock_time"

    def call(self, inp, inputs, idx=0):
        result = self._fn(inp)
        return "none" if result is None else "%d:%d" % result

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
