'''twin for hermes_cli/models.py:_base_url_looks_like_anthropic_messages.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_base_url_looks_like_anthropic_messages"
    C_FN = "ml_base_url_anthropic_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        return "true" if mod._base_url_looks_like_anthropic_messages(fx.get("base_url")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
