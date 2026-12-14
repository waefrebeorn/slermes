"""twin for hermes_cli/config_providers.py:find_provider_entry (renders inside call(): the reference's "no answer" is None,
which TwinBase would fold as an empty string)."""
import json as _j

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_providers.py"
    PY_FN = "find_provider_entry"
    C_FN = "find_provider_entry"

    def call(self, inp, inputs, idx=0):
        fx = inp if isinstance(inp, dict) else _j.loads(inp)
        return self._render(fx)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else _j.dumps(result))


    def _render(self, fx):
        r = self._fn(fx.get("providers"), fx.get("key"))
        return _j.dumps(list(r)) if r and r[0] is not None else "null"


_t = _Twin()
trace = _t.trace
run = _t.run
