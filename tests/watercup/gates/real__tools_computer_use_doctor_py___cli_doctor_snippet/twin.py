"""twin for tools/computer_use/doctor.py:_cli_doctor_snippet -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use/doctor.py"
    PY_FN = "_cli_doctor_snippet"
    C_FN = "cua_doctor_cli_doctor_snippet"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
