"""twin for gateway/hosted_room_peer.py:validate_room_link_url."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_room_peer.py"
    PY_FN = "validate_room_link_url"
    C_FN = "hrp_validate_room_link_url"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.hosted_room_peer")
        try:
            raw, sec = mod.validate_room_link_url(fx.get("value"))
            return "%s|%s" % (raw, sec)
        except Exception as e:
            return "exc:%s" % e

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
