"""twin for agent/bedrock_adapter.py:resolve_aws_auth_env_var."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/bedrock_adapter.py"
    PY_FN = "resolve_aws_auth_env_var"
    C_FN = "resolve_aws_auth_env_var"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_boto3_chain_has_credentials", None)
        try:
            if saved is not None:
                mod._boto3_chain_has_credentials = lambda instance_metadata=True: False
            r = self._fn(fx.get("env") or {})
            return "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod._boto3_chain_has_credentials = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
