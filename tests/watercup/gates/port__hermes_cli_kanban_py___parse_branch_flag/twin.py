'''twin for hermes_cli/kanban.py:_parse_branch_flag.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban.py"
    PY_FN = "_parse_branch_flag"
    C_FN = "kc31_parse_branch_flag_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban")
        try:
            r = mod._parse_branch_flag(fx.get("value"))
            return "null" if r is None else r
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
