'''twin for tools/todo_tool.py:_normalize_order.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/todo_tool.py'
    PY_FN = '_normalize_order'
    C_FN = 'todo46_normalize_order_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        items = [dict(x) for x in (fx.get("items") or [])]
        r = mod.TodoStore._normalize_order(items)
        return ",".join("%s%s" % (i.get("status", ""), "*" if i.get("parent") else "") for i in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
