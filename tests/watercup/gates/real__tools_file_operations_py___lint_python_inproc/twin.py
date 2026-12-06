"""twin for tools/file_operations.py:_lint_python_inproc (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_lint.py"
    PY_FN = "_lint_python_inproc"
    C_FN = "_lint_python_inproc"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
