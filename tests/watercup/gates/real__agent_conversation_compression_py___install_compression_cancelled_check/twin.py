'''twin for batch158:_install_compression_cancelled_check.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_install_compression_cancelled_check'
    C_FN = 'cc158_install_check_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        if fx.get('frozen'):
            class _Frozen:
                __slots__ = ()
                _compression_cancelled_check = 'OLD'
                _compression_cancelled_check_owner = 'NONE0'
            _comp = _Frozen()
        else:
            _comp = _types.SimpleNamespace(_compression_cancelled_check='OLD', _compression_cancelled_check_owner='NONE0')
        mod._install_compression_cancelled_check(_comp, fx.get('check'), fx.get('generation'))
        return f"{getattr(_comp, '_compression_cancelled_check', None)}|{getattr(_comp, '_compression_cancelled_check_owner', None)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
