"""twin for agent/learn_prompt.py:build_learn_prompt -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/learn_prompt.py"
    PY_FN = "build_learn_prompt"
    C_FN = "alp_build_learn_prompt"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
