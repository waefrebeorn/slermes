"""twin for hermes_cli/tools_config.py:_save_platform_tools."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config.py"
    PY_FN = "_save_platform_tools"
    C_FN = "_save_platform_tools"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        config = {}
        mod = self._mod
        saved = {}
        if hasattr(mod, "_toolset_allowed_for_platform"):
            saved["_toolset_allowed_for_platform"] = getattr(mod, "_toolset_allowed_for_platform")
        if hasattr(mod, "_get_plugin_toolset_keys"):
            saved["_get_plugin_toolset_keys"] = getattr(mod, "_get_plugin_toolset_keys")
        if hasattr(mod, "_configurable_keys"):
            saved["_configurable_keys"] = getattr(mod, "_configurable_keys")
        if hasattr(mod, "_platform_default_keys"):
            saved["_platform_default_keys"] = getattr(mod, "_platform_default_keys")
        if hasattr(mod, "_coerce_platform_toolsets_value"):
            saved["_coerce_platform_toolsets_value"] = getattr(mod, "_coerce_platform_toolsets_value")
        try:
            if "_toolset_allowed_for_platform" in saved:
                mod._toolset_allowed_for_platform = lambda ts, platform: True
            if "_get_plugin_toolset_keys" in saved:
                mod._get_plugin_toolset_keys = lambda: set()
            if "_configurable_keys" in saved:
                mod._configurable_keys = lambda: set()
            if "_platform_default_keys" in saved:
                mod._platform_default_keys = lambda: set()
            if "_coerce_platform_toolsets_value" in saved:
                mod._coerce_platform_toolsets_value = lambda value, platform: None
            r = self._fn(config, fx.get("platform") or "cli", set())
            return "has:%s" % ("cli" in (config.get("platform_toolsets") or {}))
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
