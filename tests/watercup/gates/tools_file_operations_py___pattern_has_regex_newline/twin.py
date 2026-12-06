"""twin for tools/file_operations.py:_pattern_has_regex_newline (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_search.py"
    PY_FN = "_pattern_has_regex_newline"
    C_FN = "backslashes"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
