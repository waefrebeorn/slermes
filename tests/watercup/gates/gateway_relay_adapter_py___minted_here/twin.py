'''twin for batch263:RelayAdapter._minted_here.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._minted_here'
    C_FN = 'cc263_minted_here_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _obj._prompt_owner_nonce = fx.get('nonce') or ''
        return str(_obj._minted_here(fx.get('prompt_id')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
