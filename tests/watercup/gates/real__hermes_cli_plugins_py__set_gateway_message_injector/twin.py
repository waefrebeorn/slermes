'''twin for batch413:set_gateway_message_injector.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'set_gateway_message_injector'
    C_FN = 'cc413_set_injector_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _self = mod.PluginManager.__new__(mod.PluginManager)
        _self._gateway_message_injector = None
        _owner = fx.get('owner') or ''
        _fn = lambda *a: True
        _fn.__name__ = fx.get('injector') or ''
        _self.set_gateway_message_injector(_owner, _fn)
        _stored = _self._gateway_message_injector
        return f"{_stored[0]}|{_stored[1].__name__}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
