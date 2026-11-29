"""twin for gateway/hosted_room_peer.py:_b64decode.

The function returns BYTES, so the trace has to be the byte values: str(b"hi") is "b'hi'", which would compare
Python's repr against the C hex dump and report a mismatch for every input no matter how correct either side is.
Hex of the bytes matches what the harness prints. A raise becomes "ERR", mirroring the harness.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_room_peer.py"
    PY_FN = "_b64decode"
    C_FN = "hrp_b64decode"

    def norm(self, c, result):
        if isinstance(result, (bytes, bytearray)):
            c.valstr(bytes(result).hex())
        else:
            c.valstr(str(result))

    def on_error(self, c, exc):
        c.valstr("ERR")


_t = _Twin()
trace = _t.trace
run = _t.run
