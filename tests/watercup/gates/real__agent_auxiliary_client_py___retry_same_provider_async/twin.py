"""twin for agent/auxiliary_client.py:_retry_same_provider_async."""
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
    PY_FN = "_retry_same_provider_async"
    C_FN = "_retry_same_provider_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_prepare_same_provider_retry", "_relay_async_completion", "_validate_llm_response")}
        try:
            if saved.get("_prepare_same_provider_retry") is not None:
                mod._prepare_same_provider_retry = lambda **kw: (types.SimpleNamespace(tag="rc"), {"model": "m"})
            if saved.get("_relay_async_completion") is not None:
                async def _relay(client, kwargs, provider=None, api_mode=None):
                    return "resp-sentinel"
                mod._relay_async_completion = _relay
            if saved.get("_validate_llm_response") is not None:
                mod._validate_llm_response = lambda resp, task: resp
            import asyncio as _aio
            r = _aio.run(self._fn(resolved_provider="openai", resolved_api_mode=None, task="compression"))
            return str(r)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
