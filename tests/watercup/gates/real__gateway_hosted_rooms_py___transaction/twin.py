"""twin for gateway/hosted_rooms.py:_transaction."""
import contextlib
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from functools import partial
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_rooms.py"
    PY_FN = "_transaction"
    C_FN = "_transaction"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "transaction", None)
        try:
            if saved is not None:
                mod.transaction = lambda connect_fn, db_path, immediate=False: contextlib.nullcontext("conn")
                fn = partial(mod.transaction, mod._connect, immediate=False) if hasattr(mod, "_connect") else mod.transaction
            ctx = mod._transaction(Path(tempfile.mkdtemp()) / "db.sqlite")
            with ctx as conn:
                return "ctx:%s" % type(conn).__name__
        finally:
            if saved is not None:
                mod.transaction = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
