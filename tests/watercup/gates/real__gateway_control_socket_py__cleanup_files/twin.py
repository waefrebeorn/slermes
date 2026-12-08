"""twin for gateway/control_socket.py:cleanup_files."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/control_socket.py"
    PY_FN = "cleanup_files"
    C_FN = "cleanup_files"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("GatewayControlServer")
        if owner_cls is None:
            return "noclass"
        fd, name = tempfile.mkstemp(prefix="gw-clean-")
        os.close(fd)
        p = Path(name)
        info = p.lstat()
        obj = object.__new__(owner_cls)
        obj._handlers = {}
        obj.private_handlers = {}
        obj.resolve_handler = None
        obj._home = Path("h")
        obj._bind_path = p
        obj._pointer_file = None
        obj._fallback_root = None
        obj._file_identities = {p: (info.st_dev, info.st_ino)}
        obj.cleanup_files()
        return str(p.exists())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
