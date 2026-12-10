'''twin for hermes_cli/plugin_capabilities.py:capability_set_hash.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugin_capabilities.py"
    PY_FN = "capability_set_hash"
    C_FN = "pcap35_capability_set_hash_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.plugin_capabilities")
        return mod.capability_set_hash(fx.get("capabilities") or [])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
