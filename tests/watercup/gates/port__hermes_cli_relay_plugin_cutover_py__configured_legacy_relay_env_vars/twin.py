'''twin for hermes_cli/relay_plugin_cutover.py:configured_legacy_relay_env_vars.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/relay_plugin_cutover.py"
    PY_FN = "configured_legacy_relay_env_vars"
    C_FN = "rpc36_configured_legacy_env_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.relay_plugin_cutover")
        _orig = getattr(mod, "LEGACY_RELAY_EXPORT_ENV_VARS", None)
        if _orig is not None:
            mod.LEGACY_RELAY_EXPORT_ENV_VARS = tuple(fx.get("legacy") or [])
        try:
            return ",".join(mod.configured_legacy_relay_env_vars(fx.get("env")))
        finally:
            if _orig is not None:
                mod.LEGACY_RELAY_EXPORT_ENV_VARS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
