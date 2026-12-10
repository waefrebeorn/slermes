'''twin for hermes_cli/kanban_swarm.py:_swarm_context.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_swarm.py"
    PY_FN = "_swarm_context"
    C_FN = "ksw31_swarm_context_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_swarm")
        return mod._swarm_context(fx.get("root_id") or "", fx.get("goal") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
