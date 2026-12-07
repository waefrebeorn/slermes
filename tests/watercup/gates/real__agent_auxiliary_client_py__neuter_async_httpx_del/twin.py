"""twin for agent/auxiliary_client.py:neuter_async_httpx_del."""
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
    PY_FN = "neuter_async_httpx_del"
    C_FN = "neuter_async_httpx_del"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub_pkg = types.ModuleType("openai")
        stub = types.ModuleType("openai._base_client")
        class _Wrapper:
            def __del__(self):
                raise RuntimeError("boom")
        stub.AsyncHttpxClientWrapper = _Wrapper
        saved_pkg = sys.modules.get("openai")
        saved_base = sys.modules.get("openai._base_client")
        try:
            sys.modules["openai"] = stub_pkg
            sys.modules["openai._base_client"] = stub
            self._fn()
            inst = _Wrapper()
            return "neutered" if type(inst).__del__.__name__ == "<lambda>" else "orig"
        finally:
            if saved_pkg is None:
                sys.modules.pop("openai", None)
            else:
                sys.modules["openai"] = saved_pkg
            if saved_base is None:
                sys.modules.pop("openai._base_client", None)
            else:
                sys.modules["openai._base_client"] = saved_base

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
