"""twin for agent/learning_mutations.py:delete_node.

delete_node returns a dict; the C port returns a compact JSON string. The twin
renders dict/list results as compact JSON (not Python repr) so the cups align.
"""
import asyncio as _aio
import inspect as _ic
import json as _j

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/learning_mutations.py"
    PY_FN = "delete_node"
    C_FN = "learning_mutations_delete_node"

    def norm(self, c, result):
        if _ic.iscoroutine(result):
            result = _aio.run(result)
        if isinstance(result, (dict, list)):
            c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
        elif result is None:
            c.valstr("")
        else:
            c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run