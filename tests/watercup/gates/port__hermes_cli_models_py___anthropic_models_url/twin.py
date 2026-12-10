'''twin for hermes_cli/models.py:_anthropic_models_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_anthropic_models_url"
    C_FN = "ms33_anthropic_models_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        return mod._anthropic_models_url(fx.get("base_url"), after_id=fx.get("after_id"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
