"""twin for gateway/slash_commands.py:_handle_help_command."""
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
    PY_MODULE = "gateway/slash_commands.py"
    PY_FN = "_handle_help_command"
    C_FN = "_handle_help_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform
        event = types.SimpleNamespace(get_command_args=lambda: fx.get("args") or "", source=types.SimpleNamespace(platform=Platform.LOCAL, profile=None), text="", content="")
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_help_command" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._check_slash_access = lambda source, perm: True
        obj._catalog_options = lambda event: {}
        obj._telegramized_command_reply = lambda event, text: text
        try:
            r = asyncio.run(obj._handle_help_command(event))
            return str(r)[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
