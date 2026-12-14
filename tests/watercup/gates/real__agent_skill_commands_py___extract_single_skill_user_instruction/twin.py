"""twin for agent/skill_commands.py:_extract_single_skill_user_instruction -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/skill_commands.py"
    PY_FN = "_extract_single_skill_user_instruction"
    C_FN = "extract_single_skill_user_instruction"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
