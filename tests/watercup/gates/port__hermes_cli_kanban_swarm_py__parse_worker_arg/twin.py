'''twin for hermes_cli/kanban_swarm.py:parse_worker_arg.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_swarm.py"
    PY_FN = "parse_worker_arg"
    C_FN = "ksw32_parse_worker_arg_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_swarm")
        try:
            r = mod.parse_worker_arg(fx.get("raw") or "")
            return "%s|%s|%s|%s" % (r.profile, r.title, r.body, ",".join(r.skills))
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
