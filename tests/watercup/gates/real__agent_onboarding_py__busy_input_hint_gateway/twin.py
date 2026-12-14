"""twin for agent/onboarding.py:busy_input_hint_gateway -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/onboarding.py"
    PY_FN = "busy_input_hint_gateway"
    C_FN = "obd_busy_input_hint_gateway"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
