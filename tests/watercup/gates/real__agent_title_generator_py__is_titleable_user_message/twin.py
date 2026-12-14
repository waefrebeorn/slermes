"""twin for agent/title_generator.py:is_titleable_user_message -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/title_generator.py"
    PY_FN = "is_titleable_user_message"
    C_FN = "title_is_titleable_user_message"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
