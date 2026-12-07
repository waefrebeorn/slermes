"""twin for gateway/run.py:_is_slack_ignored_channel."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_is_slack_ignored_channel"
    C_FN = "gw_slack_ignored_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._slack_ignored_channels_from_gateway_config
        try:
            mod._slack_ignored_channels_from_gateway_config = lambda cfg, adapter=None: list(fx.get("ignored") or [])
            return "1" if self._fn(fx.get("cfg"), fx.get("chat_id")) else "0"
        finally:
            mod._slack_ignored_channels_from_gateway_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
