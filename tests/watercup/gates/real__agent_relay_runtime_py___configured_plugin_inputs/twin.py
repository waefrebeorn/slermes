'''twin for batch122:_configured_plugin_inputs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = '_configured_plugin_inputs'
    C_FN = 'cc122_configured_plugin_inputs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        _o1 = mod._explicit_plugins_toml
        _o2 = mod.configured_legacy_relay_env_vars
        mod._explicit_plugins_toml = lambda: (_Path(fx.get('explicit')) if fx.get('explicit') else None)
        mod.configured_legacy_relay_env_vars = lambda env: list(fx.get('legacy_vars') or [])
        try:
            _r = mod._configured_plugin_inputs()
            return str(_r) if _r is not None else 'None'
        finally:
            mod._explicit_plugins_toml = _o1
            mod.configured_legacy_relay_env_vars = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
