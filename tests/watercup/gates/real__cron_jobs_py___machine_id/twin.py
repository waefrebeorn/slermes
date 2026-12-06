import os
import re
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_machine_id"
    C_FN = "machine_id"

    def call(self, inp, inputs, idx=0):
        if inp == "-":
            os.environ.pop("HERMES_MACHINE_ID", None)
        else:
            os.environ["HERMES_MACHINE_ID"] = inp
        result = self._fn()
        return re.sub(r":\d+$", ":<PID>", result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
