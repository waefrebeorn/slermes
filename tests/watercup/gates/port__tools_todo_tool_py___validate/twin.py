"""twin for tools/todo_tool.py:_validate (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/todo_tool.py"
    PY_FN = "TodoStore._validate"
    C_FN = "tdt_validate"

    def call(self, inp, inputs, idx=0):
        # Fixture is a JSON value (the item, any JSON type).
        import json as _json
        return self._fn(_json.loads(inp))

    def norm(self, c, result):
        import json as _json
        c.valstr(_json.dumps(result, separators=(",", ":")))


_t = _Twin()
trace = _t.trace
run = _t.run
