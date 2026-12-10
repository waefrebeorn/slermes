'''twin for hermes_cli/kanban_swarm.py:_require_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_swarm.py"
    PY_FN = "_require_text"
    C_FN = "ksw31_require_text_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_swarm")
        try:
            return mod._require_text(fx.get("value"), fx.get("field_name") or "")
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
