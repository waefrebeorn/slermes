"""twin for gateway/slash_commands_session.py:_resume_row_visible -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/slash_commands_session.py"
    PY_FN = "_resume_row_visible"
    C_FN = "slash_resume_row_visible"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
