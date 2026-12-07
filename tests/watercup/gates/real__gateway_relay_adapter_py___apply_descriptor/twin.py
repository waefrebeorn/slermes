"""twin for gateway/relay/adapter.py:_apply_descriptor."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_apply_descriptor"
    C_FN = "_apply_descriptor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        desc = types.SimpleNamespace(max_message_length=fx.get("max_len"), markdown_dialect=fx.get("markdown_dialect"), supports_inchannel_continuable=bool(fx.get("supports_inchannel")))
        R._apply_descriptor(desc)
        return "%s|%s|%s" % (R.MAX_MESSAGE_LENGTH, R.supports_code_blocks, R.supports_inchannel_continuable)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
