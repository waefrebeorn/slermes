"""twin for tools/file_tools.py:_check_protected_instruction_write (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/file_tools_write_guards.py"
    PY_FN = "_check_protected_instruction_write"
    C_FN = "_check_protected_instruction_write"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
