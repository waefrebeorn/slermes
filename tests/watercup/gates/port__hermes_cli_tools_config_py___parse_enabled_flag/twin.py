'''twin for hermes_cli/tools_config.py:_parse_enabled_flag.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config.py"
    PY_FN = "_parse_enabled_flag"
    C_FN = "tc37_parse_enabled_flag_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.tools_config")
        return "true" if mod._parse_enabled_flag(fx.get("value"), fx.get("default") if isinstance(fx.get("default"), bool) else True) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
