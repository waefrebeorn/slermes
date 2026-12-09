'''twin for hermes_cli/providers.py:custom_provider_aliases.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/providers.py"
    PY_FN = "custom_provider_aliases"
    C_FN = "pv_custom_provider_aliases_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.providers")
        return ",".join(sorted(mod.custom_provider_aliases(fx.get("display_name") or "", fx.get("provider_key") or "")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
