"""twin for cron/scheduler_prompt.py:_parse_wake_gate -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_prompt.py"
    PY_FN = "_parse_wake_gate"
    C_FN = "scheduler_parse_wake_gate"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
