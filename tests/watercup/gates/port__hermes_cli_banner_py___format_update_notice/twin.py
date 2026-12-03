"""twin for hermes_cli/banner.py:_format_update_notice (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/banner.py"
    PY_FN = "_format_update_notice"
    C_FN = "_format_update_notice"

    def call(self, inp, inputs, idx=0):
        # int() mirrors the C int parameter: `behind` is a commit count, and handing
        # the fn "1.5" would render "1.5 commits" in Python and "1 commits" in C --
        # a difference in the fixture, not in the port.
        return self._fn(int(float(inp)))

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
