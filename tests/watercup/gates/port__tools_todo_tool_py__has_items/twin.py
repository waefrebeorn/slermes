'''twin for tools/todo_tool.py:has_items.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/todo_tool.py'
    PY_FN = 'has_items'
    C_FN = 'todo46_has_items_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.TodoStore)
        obj._items = list(fx.get("items") or [])
        r = obj.has_items()
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
