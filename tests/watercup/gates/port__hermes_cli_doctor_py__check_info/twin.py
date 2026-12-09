"""twin for hermes_cli/doctor_report.py:check_info.

check_info prints and returns None; the observable behavior is
the printed line. Capture stdout and render it (minus the
trailing newline print() adds). The generated twin rendered a
constant "void" and measured nothing.
"""
import io
from contextlib import redirect_stdout

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/doctor_report.py"
    PY_FN = "check_info"
    C_FN = "doctor_check_info"

    def call(self, inp, inputs, idx=0):
        buf = io.StringIO()
        with redirect_stdout(buf):
            self._fn(inp)
        out = buf.getvalue()
        return out[:-1] if out.endswith("\n") else out

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
