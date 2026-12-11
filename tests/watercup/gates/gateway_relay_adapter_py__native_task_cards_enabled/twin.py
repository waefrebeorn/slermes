'''twin for batch394:RelayAdapter.native_task_cards_enabled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter.native_task_cards_enabled'
    C_FN = 'cc394_native_cards_enabled_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            def supports_native_task_cards(self):
                return bool(fx.get('base_result'))
        _self = _Sub.__new__(_Sub)
        return str(_self.native_task_cards_enabled())

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
