"""twin for terminal_backends/env_passthrough.py::register_env_passthrough.

OBSERVABLE = the JSON list of REFUSED names, which is what the reference returns and what the C port now
returns too. It used to fold the constant "void", so every fixture produced the same Python cup.

The module path in the old gate was "tools/env_passthrough.py"; the function lives in
terminal_backends/env_passthrough.py.
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "terminal_backends/env_passthrough.py"
    PY_FN = "register_env_passthrough"
    C_FN = "cli_tools_env_passthrough_register_env_passthrough"

    def call(self, inp, inputs, idx=0):
        name = "" if inp in (None, "NULL") else str(inp)
        return self._fn([name])

    def norm(self, c, result):
        try:
            names = list(result or [])
        except TypeError:
            names = []
        c.valstr(_json.dumps(names, ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
