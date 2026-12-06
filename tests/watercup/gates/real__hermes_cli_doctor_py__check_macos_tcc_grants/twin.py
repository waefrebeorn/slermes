"""twin for hermes_cli/doctor.py:check_macos_tcc_grants (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/doctor_platform.py"
    PY_FN = "check_macos_tcc_grants"
    C_FN = "check_macos_tcc_grants"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
