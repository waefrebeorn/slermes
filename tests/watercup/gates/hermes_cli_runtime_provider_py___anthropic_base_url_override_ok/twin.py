'''twin for hermes_cli/runtime_provider.py:_anthropic_base_url_override_ok.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/runtime_provider.py"
    PY_FN = "_anthropic_base_url_override_ok"
    C_FN = "rp_anthropic_override_ok_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.runtime_provider")
        return "true" if mod._anthropic_base_url_override_ok(fx.get("base_url")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
