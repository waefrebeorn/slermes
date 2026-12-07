"""twin for hermes_cli/plugins.py:list_plugins."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "list_plugins"
    C_FN = "list_plugins"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "list_plugins" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        saved_mk = getattr(mod, "manifest_key", None)
        obj = object.__new__(owner_cls)
        manifest = types.SimpleNamespace(name="plug1", kind="tool", version="1.0", description="d", source="user")
        loaded = types.SimpleNamespace(manifest=manifest, enabled=True, tools_registered=["t1"], hooks_registered=[], middleware_registered=[], commands_registered=["c1", "c2"], error=None)
        obj._plugins = {"k1": loaded}
        try:
            if saved_mk is not None:
                mod.manifest_key = lambda m: "k1"
            r = obj.list_plugins()
            return "%s|%s|%s" % (r[0].get("name"), r[0].get("key"), r[0].get("tools")) if r else "empty"
        finally:
            if saved_mk is not None:
                mod.manifest_key = saved_mk

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
