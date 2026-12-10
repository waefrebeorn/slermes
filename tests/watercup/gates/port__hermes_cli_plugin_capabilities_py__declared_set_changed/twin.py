'''twin for hermes_cli/plugin_capabilities.py:declared_set_changed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugin_capabilities.py"
    PY_FN = "declared_set_changed"
    C_FN = "pcap35_declared_set_changed_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.plugin_capabilities")
        _o1 = getattr(mod, "consent_hash", None)
        _o2 = getattr(mod, "_known", None)
        if _o1 is not None: mod.consent_hash = lambda pid, config = None: fx.get("stored")
        if _o2 is not None: mod._known = lambda it: [c for c in it if c in (fx.get("known") or [])]
        try:
            return "true" if mod.declared_set_changed("plug", fx.get("declared") or []) else "false"
        finally:
            if _o1 is not None: mod.consent_hash = _o1
            if _o2 is not None: mod._known = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
