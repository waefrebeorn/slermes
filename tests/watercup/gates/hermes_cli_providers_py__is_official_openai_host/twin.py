'''twin for hermes_cli/providers.py:is_official_openai_host.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/providers.py"
    PY_FN = "is_official_openai_host"
    C_FN = "pv_is_official_openai_host_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.providers")
        return "true" if mod.is_official_openai_host(fx.get("base_url") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
