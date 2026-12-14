"""twin for hermes_cli/tools_config_cua.py:_ps_single_quote -- the fixture is the JSON string value, the answer is that string."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config_cua.py"
    PY_FN = "_ps_single_quote"
    C_FN = "_ps_single_quote"

    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
