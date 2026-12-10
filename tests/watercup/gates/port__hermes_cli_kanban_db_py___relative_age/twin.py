'''twin for hermes_cli/kanban_db_context.py:_relative_age.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_context.py"
    PY_FN = "_relative_age"
    C_FN = "kb30c_relative_age_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_db_context")
        return mod._relative_age(fx.get("ts"), now=fx.get("now"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
