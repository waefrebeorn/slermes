'''twin for agent/learning_mutations.py:_parse_memory_id.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/learning_mutations.py"
    PY_FN = "_parse_memory_id"
    C_FN = "lm_parse_memory_id_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.learning_mutations")
        try:
            s, i, fp = mod._parse_memory_id(fx.get("node_id") or "")
            return "%s|%d|%s" % (s, i, fp)
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
