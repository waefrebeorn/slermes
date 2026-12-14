"""twin for agent/verify_hooks.py:coding_verify_guidance -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/verify_hooks.py"
    PY_FN = "coding_verify_guidance"
    C_FN = "agent_verify_hooks_coding_verify_guidance"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
