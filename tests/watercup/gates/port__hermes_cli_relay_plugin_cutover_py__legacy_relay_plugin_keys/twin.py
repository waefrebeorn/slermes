'''twin for hermes_cli/relay_plugin_cutover.py:legacy_relay_plugin_keys.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/relay_plugin_cutover.py"
    PY_FN = "legacy_relay_plugin_keys"
    C_FN = "rpc36_legacy_plugin_keys_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.relay_plugin_cutover")
        _orig = getattr(mod, "LEGACY_RELAY_PLUGIN_KEYS", None)
        if _orig is not None:
            mod.LEGACY_RELAY_PLUGIN_KEYS = frozenset(fx.get("legacy_keys") or [])
        try:
            return ",".join(mod.legacy_relay_plugin_keys(fx.get("values")))
        finally:
            if _orig is not None:
                mod.LEGACY_RELAY_PLUGIN_KEYS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
