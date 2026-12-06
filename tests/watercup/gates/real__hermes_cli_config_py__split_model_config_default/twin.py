import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "split_model_config_default"
    C_FN = "split_model_config_default"

    def call(self, inp, inputs, idx=0):
        model, provider = self._fn(json.loads(inp))
        return "%s|%s" % (model, provider)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
