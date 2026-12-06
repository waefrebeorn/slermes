"""twin for hermes_cli/config.py:get_compatible_custom_providers (via
config_providers impl). Fixtures are CFG_JSON; pack dump(result)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "get_compatible_custom_providers"
    C_FN = "config_py_get_compatible_custom_providers"

    def call(self, inp, inputs, idx=0):
        result = self._fn(json.loads(inp))
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
