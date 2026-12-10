'''twin for hermes_cli/plugin_capabilities.py:granted_capabilities.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugin_capabilities.py"
    PY_FN = "granted_capabilities"
    C_FN = "pcap35_granted_capabilities_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.plugin_capabilities")
        _o1 = getattr(mod, "_plugin_entry", None)
        _o2 = getattr(mod, "_known", None)
        if _o1 is not None: mod._plugin_entry = lambda pid, config = None: fx.get("entry") or {}
        if _o2 is not None: mod._known = lambda it: [c for c in it if c in (fx.get("known") or [])]
        try:
            return ",".join(sorted(mod.granted_capabilities("plug")))
        finally:
            if _o1 is not None: mod._plugin_entry = _o1
            if _o2 is not None: mod._known = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
