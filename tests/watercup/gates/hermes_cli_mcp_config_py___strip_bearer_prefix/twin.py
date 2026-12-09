'''twin for hermes_cli/mcp_config.py:_strip_bearer_prefix.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/mcp_config.py"
    PY_FN = "_strip_bearer_prefix"
    C_FN = "mcfg_strip_bearer_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.mcp_config")
        r = mod._strip_bearer_prefix(fx.get("token"))
        return r if isinstance(r, str) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
