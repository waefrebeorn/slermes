"""twin for gateway/platforms/base.py:_wire_plugin_handlers."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_wire_plugin_handlers"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.plugins as _plugs
        class _Sub(mod.BasePlatformAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        R = object.__new__(_Sub)
        from gateway.config import Platform as _Platform
        R.platform = _Platform.DISCORD
        native = ("native-obj",)
        R._plugin_handler_native = native if fx.get("native_same") else ("other-obj",)
        if fx.get("wired_before") is not None:
            R._plugin_handlers_wired = set()
            for w in fx.get("wired_before") or []:
                pn, qn = w.split("|", 1)
                R._plugin_handlers_wired.add((pn, qn))
        else:
            R._plugin_handlers_wired = None
        called = []
        factories = []
        for spec in fx.get("factories") or []:
            class _F:
                pass
                def __call__(self, nat, adapter, _spec=spec):
                    called.append(self.__qualname__)
                    if _spec.get("raises"):
                        raise RuntimeError("factory boom")
            _f = _F()
            _f.__qualname__ = spec.get("qualname") or "factory"
            factories.append((_f, spec.get("plugin") or ""))
        class _Mgr:
            def get_platform_handler_factories(self, platform_value):
                return factories
        saved = _plugs.get_plugin_manager
        try:
            _plugs.get_plugin_manager = lambda: _Mgr()
            R._wire_plugin_handlers(native)
            return ",".join(called)
        finally:
            _plugs.get_plugin_manager = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
