"""twin for agent/credits_tracker.py:_credits_state_from_account -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credits_tracker.py"
    PY_FN = "_credits_state_from_account"
    C_FN = "crt_credits_state_from_account"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
