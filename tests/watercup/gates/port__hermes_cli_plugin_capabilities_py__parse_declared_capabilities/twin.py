'''twin for hermes_cli/plugin_capabilities.py:parse_declared_capabilities.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugin_capabilities.py"
    PY_FN = "parse_declared_capabilities"
    C_FN = "pcap35_parse_declared_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.plugin_capabilities")
        _orig = getattr(mod, "VALID_CAPABILITY_IDS", None)
        if _orig is not None:
            mod.VALID_CAPABILITY_IDS = frozenset(fx.get("valid") or [])
        try:
            return ",".join(mod.parse_declared_capabilities(fx.get("raw"), "plug"))
        finally:
            if _orig is not None:
                mod.VALID_CAPABILITY_IDS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
