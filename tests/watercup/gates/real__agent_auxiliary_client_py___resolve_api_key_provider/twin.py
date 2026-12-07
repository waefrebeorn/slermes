"""twin for agent/auxiliary_client.py:_resolve_api_key_provider."""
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
    PY_FN = "_resolve_api_key_provider"
    C_FN = "_resolve_api_key_provider"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        auth_stub = types.ModuleType("hermes_cli.auth")
        auth_stub.PROVIDER_REGISTRY = {}
        auth_stub.is_provider_explicitly_configured = lambda pid: False
        auth_stub.resolve_api_key_provider_credentials = lambda pid: None
        plugin_stub = types.ModuleType("hermes_cli.auth_plugin_providers")
        plugin_stub.canonical_registry_rows = lambda: []
        saved_a = sys.modules.get("hermes_cli.auth")
        saved_p = sys.modules.get("hermes_cli.auth_plugin_providers")
        try:
            sys.modules["hermes_cli.auth"] = auth_stub
            sys.modules["hermes_cli.auth_plugin_providers"] = plugin_stub
            client, model = self._fn()
            return "%s|%s" % (client, model)
        finally:
            if saved_a is None:
                sys.modules.pop("hermes_cli.auth", None)
            else:
                sys.modules["hermes_cli.auth"] = saved_a
            if saved_p is None:
                sys.modules.pop("hermes_cli.auth_plugin_providers", None)
            else:
                sys.modules["hermes_cli.auth_plugin_providers"] = saved_p

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
