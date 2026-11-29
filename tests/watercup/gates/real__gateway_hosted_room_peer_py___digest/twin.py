"""twin for gateway/hosted_room_peer.py:_digest.

Returns the value on success and raises on a malformed digest; the harness models that as the value or "ERR", so
the raise has to be rendered the same way here (on_error) or every invalid case mismatches by construction.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_room_peer.py"
    PY_FN = "_digest"
    C_FN = "hrp_is_digest"

    def norm(self, c, result):
        c.valstr(str(result))

    def on_error(self, c, exc):
        c.valstr("ERR")


_t = _Twin()
trace = _t.trace
run = _t.run
