'''twin for batch58:_resolve_custom_provider_input.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_commands.py'
    PY_FN = '_resolve_custom_provider_input'
    C_FN = 'auth58_resolve_custom_provider_input_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _og = mod._get_custom_provider_entries
        mod._get_custom_provider_entries = lambda: _copy.deepcopy(fx.get('entries') or [])
        try:
            return mod._resolve_custom_provider_input(fx.get('raw'))
        finally:
            mod._get_custom_provider_entries = _og

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
