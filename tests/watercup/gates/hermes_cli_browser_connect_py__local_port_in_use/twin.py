"""twin for hermes_cli_browser_connect_py__local_port_in_use.

The cup is an explicit canonical line built the same way on both sides; the reference answers a
list/bool/int whose str() alone loses the input that produced it.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "local_port_in_use"

    def call(self, inp, inputs, idx=0):
        self._arg = inp
        return self._fn(_coerce(inp))

    def norm(self, c, result):
        port = self._arg
        c.valstr("p=%s;in_use=%d" % (port, 1 if result else 0))


def _coerce(v):
    try:
        return int(v)
    except (TypeError, ValueError):
        return v


_t = _Twin()
trace = _t.trace
run = _t.run
