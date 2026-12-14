"""twin for hermes_cli/config.py:_phantom_sibling.

Renders inside call(): the reference answers None when there is no phantom, and TwinBase folds a None
return as an empty string -- which would disagree with the port's "null".
"""
import json as _j

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_phantom_sibling"
    C_FN = "phantom_sibling"

    def call(self, inp, inputs, idx=0):
        fx = inp if isinstance(inp, dict) else _j.loads(inp)
        return _j.dumps(self._fn(fx.get("container"), fx.get("part")))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else _j.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run
