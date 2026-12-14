"""twin for terminal_backends/environment_session_env.py:_cwd_marker -- the fixture is the JSON string value."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "terminal_backends/environment_session_env.py"
    PY_FN = "_cwd_marker"
    C_FN = "_cwd_marker"

    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
