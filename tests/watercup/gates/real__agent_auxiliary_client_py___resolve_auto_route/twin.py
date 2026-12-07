"""twin for agent/auxiliary_client.py:_resolve_auto_route."""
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
    PY_FN = "_resolve_auto_route"
    C_FN = "_resolve_auto_route"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_main_route_target", "_try_main_provider_route", "_try_configured_fallback_chain", "_try_openrouter", "_try_nous", "_try_custom_endpoint", "_try_codex", "_resolve_api_key_provider", "_normalize_main_runtime", "_warn_stale_openai_base_url")}
        try:
            if saved.get("_normalize_main_runtime") is not None:
                mod._normalize_main_runtime = lambda rt: {}
            if saved.get("_warn_stale_openai_base_url") is not None:
                mod._warn_stale_openai_base_url = lambda p: None
            if saved.get("_main_route_target") is not None:
                mod._main_route_target = lambda runtime, task: (None, None, None, None, "")
            for _k in ("_try_main_provider_route",):
                if saved.get(_k) is not None:
                    setattr(mod, _k, lambda *a, **kw: None)
            if saved.get("_try_configured_fallback_chain") is not None:
                mod._try_configured_fallback_chain = lambda *a, **kw: (None, None, "")
            for _k in ("_try_openrouter", "_try_nous", "_try_custom_endpoint", "_try_codex", "_resolve_api_key_provider"):
                if saved.get(_k) is not None:
                    setattr(mod, _k, lambda *a, **kw: (None, None))
            client, model, label = self._fn(None, fx.get("task"))
            return "%s|%s|%s" % (client, model, label)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
