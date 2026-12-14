"""twin for hermes_cli/config_providers.py:stringify_provider_map (renders inside call(): the reference's "no answer" is None,
which TwinBase would fold as an empty string)."""
import json as _j

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_providers.py"
    PY_FN = "stringify_provider_map"
    C_FN = "stringify_provider_map"

    def call(self, inp, inputs, idx=0):
        fx = inp if isinstance(inp, dict) else _j.loads(inp)
        return self._render(fx)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else _j.dumps(result))


    def _render(self, fx):
        return _j.dumps(self._fn(fx))


_t = _Twin()
trace = _t.trace
run = _t.run
