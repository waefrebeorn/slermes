"""twin for gateway/hosted_room_links.py::_short_string.

The reference is identifier(str(value or ""), label=field, error=HostedRoomPeerError, max_chars=256,
pattern=None, invalid=f"{field} is invalid") -- it raises on empty or over-long values; the C returns NULL
for that case and the harness folds "!invalid". The old twin folded str(result) and the C was an echo stub.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_room_links.py"
    PY_FN = "_short_string"
    C_FN = "short_string"

    def call(self, inp, inputs, idx=0):
        text = "" if inp is None else str(inp)
        try:
            return self._fn(text, "room")
        except Exception:
            return "!invalid"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else "!invalid")


_t = _Twin()
trace = _t.trace
run = _t.run
