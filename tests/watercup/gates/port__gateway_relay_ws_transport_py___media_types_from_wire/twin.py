'''twin for gateway/relay/ws_transport.py:_media_types_from_wire.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/ws_transport.py"
    PY_FN = "_media_types_from_wire"
    C_FN = "rws_media_types_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.relay.ws_transport")
        return ",".join(mod._media_types_from_wire(fx.get("raw") or {}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
