"""twin for hermes_cli/config.py:redact_config_value.

Fixtures are JSON values; pack json.dumps of the redacted copy.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_secret_display.py"
    PY_FN = "redact_config_value"
    C_FN = "config_redact_config_value_json"

    def call(self, inp, inputs, idx=0):
        result = self._fn(json.loads(inp))
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
