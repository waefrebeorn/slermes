'''twin for persistence/sqlite/gateway/hosted_room_driver.py:_lease_from_row.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/gateway/hosted_room_driver.py"
    PY_FN = "_lease_from_row"
    C_FN = "dr_lease_from_row_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("persistence.sqlite.gateway.hosted_room_driver")
        r = mod._lease_from_row(fx.get("row") or {}, reclaimed=bool(fx.get("reclaimed")))
        return "%s|%s|%s|%s|%s|%r|%r" % (r.room_id, r.gateway_id, r.authority_epoch, r.process_generation, r.lease_generation, r.expires_at, r.reclaimed)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
