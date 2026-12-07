"""twin for hermes_cli/main.py:_parse_pe_machine."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_parse_pe_machine"
    C_FN = "_parse_pe_machine"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile, struct as _struct
        td = Path(tempfile.mkdtemp())
        p = td / "x.exe"
        if fx.get("truncated"):
            p.write_bytes(b"MZ" + b"\x00" * 10)
        else:
            buf = bytearray(512)
            buf[0:2] = b"MZ"
            _struct.pack_into("<I", buf, 0x3C, 128)
            buf[128:132] = b"PE\x00\x00"
            _struct.pack_into("<H", buf, 128 + 4, int(fx.get("machine") or 0x8664))
            p.write_bytes(bytes(buf))
        try:
            r = self._fn(p)
            return str(r)
        except ValueError:
            return "raise:ValueError"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
