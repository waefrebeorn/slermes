'''twin for batch413:clear_gateway_message_injector.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'clear_gateway_message_injector'
    C_FN = 'cc413_clear_injector_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _self = mod.PluginManager.__new__(mod.PluginManager)
        _owner = object()
        _self._gateway_message_injector = (_owner, lambda *a: True) if fx.get('has_injector') else None
        _self.clear_gateway_message_injector(_owner if fx.get('owner_match') else object())
        return str(_self.has_gateway_message_injector)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
