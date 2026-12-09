'''twin for hermes_cli/mcp_config.py:_parse_env_assignments.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/mcp_config.py"
    PY_FN = "_parse_env_assignments"
    C_FN = "mcfg_parse_env_assignments_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.mcp_config")
        try:
            r = mod._parse_env_assignments(fx.get("raw_env"))
            return ",".join("%s=%s" % kv for kv in r.items())
        except Exception as e:
            return "exc:%s" % e

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
