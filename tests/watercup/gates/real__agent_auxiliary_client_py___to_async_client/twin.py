"""twin for agent/auxiliary_client.py:_to_async_client."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_to_async_client"
    C_FN = "_to_async_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub_mod = types.ModuleType("openai")
        stub_mod.AsyncOpenAI = object
        saved_oai = sys.modules.get("openai")
        probe = self._mod._AuxProbeClientStub(api_key="k", base_url="u")
        try:
            sys.modules["openai"] = stub_mod
            client, model = self._fn(probe, "m1")
            return "%s|%s" % ("same" if client is probe else "wrapped", model)
        finally:
            if saved_oai is None:
                sys.modules.pop("openai", None)
            else:
                sys.modules["openai"] = saved_oai

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
