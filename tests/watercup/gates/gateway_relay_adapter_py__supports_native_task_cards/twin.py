'''twin for batch394:RelayAdapter.supports_native_task_cards.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter.supports_native_task_cards'
    C_FN = 'cc394_supports_task_cards_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _self = mod.RelayAdapter.__new__(mod.RelayAdapter)
        _self.descriptor = _types.SimpleNamespace(supported_ops=fx.get('ops'))
        return str(_self.supports_native_task_cards())

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
