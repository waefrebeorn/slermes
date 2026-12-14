"""twin for tools/file_operations_lint.py:_lint_json_inproc -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_lint.py"
    PY_FN = "_lint_json_inproc"
    C_FN = "file_lint_json"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
