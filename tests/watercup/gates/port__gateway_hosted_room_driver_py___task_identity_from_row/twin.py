'''twin for persistence/sqlite/gateway/hosted_room_driver.py:_task_identity_from_row.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/gateway/hosted_room_driver.py"
    PY_FN = "_task_identity_from_row"
    C_FN = "dr_task_identity_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("persistence.sqlite.gateway.hosted_room_driver")
        r = mod._task_identity_from_row(fx.get("row") or {})
        return "%s|%s|%s|%s" % (r.room_id, r.task_id, r.thread_id, r.turn_id)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
