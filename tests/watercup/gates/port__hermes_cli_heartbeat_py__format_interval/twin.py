"""twin for hermes_cli/heartbeat.py:format_interval (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/heartbeat.py"
    PY_FN = "format_interval"
    C_FN = "format_interval"

    # int() mirrors the C int parameter: the API takes a count of seconds.
    def call(self, inp, inputs, idx=0):
        return self._fn(int(float(inp)))

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
