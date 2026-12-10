'''twin for batch152:_clear_compression_cancelled_check_if_owner.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_clear_compression_cancelled_check_if_owner'
    C_FN = 'cc152_clear_if_owner_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        if fx.get('frozen'):
            class _Frozen:
                __slots__ = ()
                _compression_cancelled_check = 'CB'
                _compression_cancelled_check_owner = None
            _Frozen._compression_cancelled_check_owner = fx.get('owner')
            _comp = _Frozen()
        else:
            _comp = _types.SimpleNamespace(_compression_cancelled_check='CB',
                                           _compression_cancelled_check_owner=fx.get('owner'))
        _r = mod._clear_compression_cancelled_check_if_owner(_comp, fx.get('generation'))
        return f"{_r}|{getattr(_comp, '_compression_cancelled_check', None)}|{getattr(_comp, '_compression_cancelled_check_owner', None)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
