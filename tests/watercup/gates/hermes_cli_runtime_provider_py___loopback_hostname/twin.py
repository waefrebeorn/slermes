'''twin for hermes_cli/runtime_provider.py:_loopback_hostname.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/runtime_provider.py"
    PY_FN = "_loopback_hostname"
    C_FN = "rp_loopback_hostname_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.runtime_provider")
        return "true" if mod._loopback_hostname(fx.get("host")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
