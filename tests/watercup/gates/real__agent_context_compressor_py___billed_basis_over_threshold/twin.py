'''twin for batch328:_billed_basis_over_threshold.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_billed_basis_over_threshold'
    C_FN = 'cc328_billed_over_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Self(mod.ContextCompressor):
            pass
        _self = _Self.__new__(_Self)
        _tv = fx.get('threshold')
        _self.threshold_tokens = int(_tv) if isinstance(_tv, (int, float)) and not isinstance(_tv, bool) else _tv
        _cur = fx.get('current')
        return str(_self._billed_basis_over_threshold(_cur))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
