"""twin for agent/learning_graph.py:_related.

The C harness passes the raw fixture string to learning_graph_related(const
char *fm_json), which parses it. The Python _related(fm: dict) needs the parsed
object, so the twin json-loads the fixture before calling it.
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph.py"
    PY_FN = "_related"
    C_FN = "learning_graph_related"

    def call(self, inp, inputs, idx=0):
        fm = _json.loads(inp) if isinstance(inp, str) else inp
        fn = getattr(self._mod, self.PY_FN)
        return fn(fm)

    def norm(self, c, result):
            import json as _j
            if isinstance(result, (list, dict)):
                c.valstr(_j.dumps(result, separators=(",", ":")))
            else:
                c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run