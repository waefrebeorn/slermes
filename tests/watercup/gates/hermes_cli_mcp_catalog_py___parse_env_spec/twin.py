'''twin for hermes_cli/mcp_catalog.py:_parse_env_spec.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/mcp_catalog.py"
    PY_FN = "_parse_env_spec"
    C_FN = "mc_parse_env_spec_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.mcp_catalog")
        try:
            r = mod._parse_env_spec(fx.get("raw"))
            return "%s|%s|%d|%d|%s" % (r.name, r.prompt, 1 if r.required else 0, 1 if r.secret else 0, r.default)
        except Exception as e:
            return "exc:%s" % e

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
