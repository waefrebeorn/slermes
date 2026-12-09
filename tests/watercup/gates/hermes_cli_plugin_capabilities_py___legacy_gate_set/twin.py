'''twin for hermes_cli/plugin_capabilities.py:_legacy_gate_set.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugin_capabilities.py"
    PY_FN = "_legacy_gate_set"
    C_FN = "pcap_legacy_gate_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.plugin_capabilities")
        import types as _types
        lp = fx.get("legacy_path")
        spec = _types.SimpleNamespace(legacy_path=tuple(lp) if lp else None)
        return "true" if mod._legacy_gate_set(fx.get("entry") or {}, spec) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
